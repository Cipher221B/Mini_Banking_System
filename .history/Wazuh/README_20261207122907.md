# Wazuh Integration for MiniBanking

This folder holds everything on the **Wazuh side** of the MiniBanking SOC project:
how logs reach Wazuh, which detection rules I wrote, how to run it again, and what went wrong along the way.

> Status: log pipeline verified end to end (app -> Collector -> JSON -> agent -> manager -> alert).
> Rule `100101` fires on real logs. Rule `100102` (brute-force) passes the syntax check; its trigger test is still pending.

---

## 1. Goal

Turn the logs produced by MiniBanking into **alerts** that a SOC analyst can triage and investigate.

```text
MiniBanking (CLI) -> SQL Server -> Collector -> Banking_logs/*.json
                                                     |
                                              Wazuh agent (Windows)
                                                     |
                              Wazuh manager (Docker): decode -> rules -> alert
                                                     |
                                     indexer -> dashboard (https://localhost)
```

Detection rules live in this repo and are copied into the manager. The repo is the source of truth.

## 2. Environment used

| Part | Version / detail |
|---|---|
| Wazuh manager, indexer, dashboard | 4.12.0, Docker, `single-node` deployment from the official `wazuh-docker` repo (tag `v4.12.0`) |
| Wazuh agent | Windows, same machine as the app. Keep the agent version **not newer** than the manager |
| App and Collector | C++ (MSYS2 MinGW64), SQL Server, ODBC Driver 17 |
| Docker | Docker Desktop on Windows |

Official docs: <https://documentation.wazuh.com/current/deployment-options/docker/wazuh-container.html>
Rule syntax (4.12): <https://documentation.wazuh.com/4.12/user-manual/ruleset/ruleset-xml-syntax/rules.html>

## 3. Folder layout

```text
wazuh/
  README.md                       <- this file
  agent/localfile.xml             <- the <localfile> blocks added to the agent ossec.conf
  rules/minibanking_rules.xml     <- my detection rules
  rules/local_rules.original.xml  <- copy of the old rule 100001 found in the manager (backup)
  docker/README.md                <- optional: your own notes about the wazuh-docker folder on your machine
```

Do **not** copy the whole `wazuh-docker` repo into this project. Clone it next to the project instead.

## 4. First-time setup of the Wazuh stack

Run in PowerShell, outside this repo (for example in your user folder):

```powershell
git ls-remote --tags https://github.com/wazuh/wazuh-docker.git v4.12.0   # check the tag exists
git clone https://github.com/wazuh/wazuh-docker.git -b v4.12.0
cd wazuh-docker\single-node
docker compose -f generate-indexer-certs.yml run --rm generator            # create TLS certificates (once)
docker compose up -d
```

Wait 1-2 minutes, then open `https://localhost` (the browser warns about a self-signed certificate; that is normal for a lab). Login credentials are defined in the `wazuh-docker` files. Never commit them.

**Port 55000 problem on Windows.** `docker compose up -d` may fail with
`ports are not available: exposing port TCP 0.0.0.0:55000 ... forbidden by its access permissions`.
Windows had reserved that port range. Fix: edit `docker-compose.yml`, in the `wazuh.manager` service change the **left** number only:

```yaml
- "56000:55000"     # host port : container port (any free host port works)
```

Check reserved ranges with: `netsh interface ipv4 show excludedportrange protocol=tcp`.
Do **not** change ports 1514 and 1515: the agent connects to `127.0.0.1:1514`.

## 5. Agent configuration

The agent must read the three JSON files written by the Collector. Add these blocks inside `<ossec_config>` of the agent `ossec.conf`
(default location `C:\Program Files (x86)\ossec-agent\ossec.conf`). Replace `<REPO>` with your project path:

```xml
<localfile>
  <location><REPO>\Banking_logs\authentication_log.json</location>
  <log_format>json</log_format>
</localfile>
<localfile>
  <location><REPO>\Banking_logs\activity_log.json</location>
  <log_format>json</log_format>
</localfile>
<localfile>
  <location><REPO>\Banking_logs\transaction_log.json</location>
  <log_format>json</log_format>
</localfile>
```

How to edit and apply:

1. The file needs administrator rights. Open **Wazuh Agent Manager** -> **Manage** -> **Edit Configuration**, or open an editor as administrator.
2. Save, then restart the agent: **Wazuh Agent Manager -> Restart**, or in an **administrator** PowerShell: `Restart-Service -Name WazuhSvc`.
3. The agent reads only lines written **after it starts reading** the file (observed behaviour). Create a new event after each restart.

The agent `ossec.conf` also points to the manager: `<address>127.0.0.1</address>`, port `1514`, TCP. This works because Docker publishes the manager ports on the host.

## 6. Detection rules

File: `rules/minibanking_rules.xml`. Rule IDs 100100-100119 are reserved for authentication rules. Later groups (planned): 100120+ transfers, 100140+ admin actions, 100160+ correlation.

| ID | Level | What it detects | MITRE | Status |
|---|---|---|---|---|
| 100100 | 0 | Base rule: JSON event with `category = Authentication` (level 0 = no alert) | - | Verified with `wazuh-logtest` |
| 100101 | 5 | Failed login, `detail = WRONG_PASSWORD` | T1110 Brute Force | Verified end to end |
| 100102 | 10 | Repeated `100101` (`frequency=6`, `timeframe=120`, same `userid`) | T1110 Brute Force | Syntax OK; trigger test pending |

Important details learned the hard way:

- In rule files use the **plain field names** shown in `wazuh-logtest` Phase 2 (`category`, `detail`, `userid`). The `data.` prefix appears only in `alerts.json` and in the dashboard. Writing `data.detail` in a rule means the rule never matches.
- Wazuh writes an alert only when the matching rule level is **3 or higher** (default threshold). A level 0 rule never produces an alert; it is only a parent for other rules.
- The manager already contained an older rule `100001` ("Any JSON Event", level 5, group `banking`) in `local_rules.xml`, created in an earlier setup. In tests the specific rule `100101` fired instead of it. It is expected to alert on other JSON events that no specific rule matches (not verified yet). Back it up in `rules/local_rules.original.xml` before changing or removing it.

### Load rules into the manager

Run from the project root. Always edit the file **in the repo**, then copy it:

```powershell
docker cp wazuh\rules\minibanking_rules.xml single-node-wazuh.manager-1:/var/ossec/etc/rules/
docker exec single-node-wazuh.manager-1 /var/ossec/bin/wazuh-analysisd -t      # syntax check: no error output = OK
docker restart single-node-wazuh.manager-1                                      # wait 30-60 s
```

If `-t` prints an error, fix the file first and do **not** restart. If it complains about file access, run
`docker exec single-node-wazuh.manager-1 chown wazuh:wazuh /var/ossec/etc/rules/minibanking_rules.xml`.

### Test a rule without running the app

```powershell
docker exec -it single-node-wazuh.manager-1 /var/ossec/bin/wazuh-logtest
```

Paste one JSON log line (without code fences), for example:

```text
{"action":"LOGIN","category":"Authentication","detail":"WRONG_PASSWORD","event_time":"2026-12-05T07:43:22.3533333+07:00","ip_address":"10.0.0.10","status":"FAILED","target_accountid":1,"userid":1}
```

Phase 2 should show decoder `json` and the fields. Phase 3 should show rule `100101` (level 5, MITRE T1110). Pasting the same line several times in one session lets you test frequency rules.

## 7. Daily workflow

Start:

1. Start Docker Desktop. In `wazuh-docker\single-node`: `docker compose up -d` (wait 1-2 minutes).
2. Make sure the agent service `WazuhSvc` is running.
3. Start the Collector **from the `Collector` folder** (it writes to `../Banking_logs`).
4. Start the application **from the `Application` folder** (it reads `ip_profile.txt` with a relative path).

Stop: `Ctrl+C` in the Collector, then `docker compose stop` in `single-node`.
Never run `docker compose down -v` unless you want to delete all Wazuh data.

## 8. Verify end to end

1. With the Collector running, log in with a wrong password once in the app.
2. Wait about 15 seconds (the Collector polls the database every 10 seconds).
3. Check the manager:

```powershell
docker exec single-node-wazuh.manager-1 grep -E "minibanking" /var/ossec/logs/alerts/alerts.json | Select-Object -Last 3
```

4. Dashboard: open agent **Cyber-PC** -> **Events**. Search `rule.id:100101`. Set the time range to at least **Last 15 minutes** and remove leftover filters (for example `rule.groups: sca`).

Expected alert fields: `rule.id = 100101`, `rule.mitre.id = T1110`, `agent.name`, `data.userid`, `data.detail`, and `location` = the JSON file path.

## 9. Observations and limitations

- **Events arrive in bursts.** Two log lines with `event_time` 7 seconds apart reached the manager within 1 ms, because the Collector sends batches. I assume `timeframe` in rules is counted on arrival time, not on `event_time` (not verified). Keep this in mind when choosing thresholds.
- **IP addresses are simulated.** The app takes the IP from `ip_profile.txt` by phone number. A `USER_NOT_FOUND` event still has an `ip_address`. This limits how realistic IP-based scenarios are.
- **Transaction logs have no `userid` and no `ip_address`**, only `from_accountid` and `to_accountid`, while authentication logs use `userid` and `target_accountid`. Correlating login -> password change -> transfer needs one common account field added by the Collector.
- By default the dashboard shows alerts only. Logs that match no rule do not appear. To see every event for debugging, enable full archiving on the manager (see the Wazuh documentation; not used in this project yet).
- The agent also sends default modules (SCA, vulnerability detection, FIM). Their alerts are noise for this project and can be ignored.

## 10. Troubleshooting

| Symptom | Likely cause | What to do |
|---|---|---|
| `docker ps` shows no Wazuh containers | `docker ps` lists running containers only | Use `docker ps -a` and `docker compose ls --all`; start with `docker compose up -d` in `single-node` |
| Dashboard container `Exited (1)` right after creation | It was started alone from the image (play button in the Images tab) | Remove it (`docker rm <name>`) and use `docker compose up -d` instead |
| Port 55000 bind error on `compose up` | Windows reserved that port range | Change the host port, see section 4 |
| `Restart-Service : Cannot open WazuhSvc service` | PowerShell is not running as administrator | Open PowerShell with **Run as administrator**, or use the Restart button in Wazuh Agent Manager |
| Cannot open `ossec.conf` | Protected folder | Use Agent Manager -> Manage -> Edit Configuration, or an editor as administrator |
| Agent log: `Unable to connect ... 1514 ... actively refused` at startup | Manager is not ready yet | Wait 1-2 minutes; the agent retries and reconnects |
| Agent log: `Lost connection with manager` after you restart the manager | Normal during restart | It reconnects within about 30 seconds |
| Dashboard shows the agent as **Active** but nothing arrives | Dashboard status lags; the agent service may be stopped | Check `Get-Service WazuhSvc` and the end of the agent `ossec.log` |
| No alerts at all although the app writes logs | Agent reads a wrong folder, the service is stopped, or the new config was never loaded | Compare `<location>` paths with the real `Banking_logs` folder; restart the agent; create a **new** event |
| Old log lines never show up | The agent sends only lines written after it starts reading | Generate new events after the restart |
| `wazuh-logtest` Phase 3 matches nothing (or only another rule) | Rule uses `data.` prefix, or the rule file is not loaded | Remove `data.` from `<field name=...>`; check `ls -l /var/ossec/etc/rules/`; run `wazuh-analysisd -t` |
| Alert exists in `alerts.json` but the dashboard is empty | Time range too short (for example "Last 1 second") or a leftover filter | Use Last 15 minutes or more; remove the `rule.groups: sca` filter; wait 30 s and refresh |
| `alerts.json` time differs from `ossec.log` time | `alerts.json` uses UTC, the agent log uses local time (UTC+7 here) | Convert before comparing |
| `wazuh-analysisd -t` prints an error | Syntax problem or duplicate rule ID | Fix the file; do not restart the manager |
| Banner "New release is available" | Dashboard update notice | Dismiss it. Do not upgrade now: agent and manager versions must stay compatible |
| Rules disappear after recreating containers | Normal files vs volume: only data in Docker volumes survives | Rules survived container removal in this setup (an old rule file was still there), but always keep rules in the repo and re-copy them |

## 11. Useful commands

| Task | Command |
|---|---|
| List agents (manager view) | `docker exec single-node-wazuh.manager-1 /var/ossec/bin/agent_control -l` |
| Manager log | `docker exec single-node-wazuh.manager-1 tail -n 50 /var/ossec/logs/ossec.log` |
| Raw alerts | `docker exec single-node-wazuh.manager-1 tail -n 5 /var/ossec/logs/alerts/alerts.json` |
| Agent log (admin PowerShell) | `Get-Content "C:\Program Files (x86)\ossec-agent\ossec.log" -Tail 40` |
| Agent service state | `Get-Service WazuhSvc` |
| Stack state | `docker compose ps` (inside `single-node`) |

## 12. Security notes

- Do not commit Wazuh credentials, `.env` files, or an `ossec.conf` that contains real IP addresses or user names.
- Suggested `.gitignore` entries: `*.log`, `system.log`, `collector.log`.
- This is a lab with synthetic data. Do not use these rules or settings as a production baseline.
