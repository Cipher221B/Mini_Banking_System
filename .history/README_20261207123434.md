# 🏦 MiniBanking SIEM Lab
(Simulating banking operations, authentication flows, and security telemetry for SIEM correlation, detection engineering, and analysis)

## 🔄 Security Telemetry Pipeline

The project implements a complete telemetry pipeline that simulates how security events are generated, processed, detected, and delivered to a SIEM platform.

The overall workflow is illustrated below.

```
Application
      │
      ▼
SQL Server
(Auth_Logs / Activity_Logs / Transactions)
      │
      ▼
Collector
(Incremental Batch Reading + Normalization)
      │
      ▼
Banking_logs
(JSON Telemetry Files)
      │
      ▼
Wazuh Agent (Windows)
      │
      ▼
Wazuh Manager (Docker)
(Decoding + Custom Detection Rules + MITRE ATT&CK mapping)
      │
      ▼
Alerts ──► Wazuh Indexer ──► Wazuh Dashboard
```

Each component has a dedicated responsibility:

- **Application** generates security-related events and stores them in SQL Server.
- **Collector** continuously synchronizes newly created records using checkpoint-based incremental collection.
- **Banking_logs** acts as the telemetry source consumed by the Wazuh Agent.
- **Wazuh** decodes the JSON telemetry, applies the custom detection rules of this project, and indexes and visualizes the resulting alerts.

## 📌 Project Overview

Mini Banking is a CLI-based banking simulation system
built with C++ and connected to a local SQL Server
through ODBC.

The project simulates a simplified banking environment while focusing on security engineering concepts such as authentication, authorization, security telemetry generation, log normalization, SIEM integration, and detection engineering.

The system consists of four major components:

`Application` – Simulates banking operations and generates security events.
`Collector` – Collects security logs from SQL Server, normalizes them into JSON telemetry, and prepares them for SIEM ingestion.
`Shared` – Provides reusable database, logging, and utility components shared by both the Application and Collector.
`Wazuh` – Contains the SIEM-side work: agent configuration, custom detection rules, and the operating notes for the Dockerized Wazuh stack.

The project focuses on:

- Authentication flow (registration, login, session control, and validation before sensitive actions).

- Authorization flow (simulated through user/account state management).

- Transaction simulation (including transfer operations and activity tracking).

- Security logging and telemetry generation (authentication logs, transaction logs, activity logs, and system error logging).

- Role-based operations (user/admin functionality separation).

- Simulated IP address generation for telemetry and SIEM-oriented analysis.

- Batch log collection, normalization, and SIEM-oriented event pipelines.

- Detection rules mapped to MITRE ATT&CK, tested against telemetry produced by the application itself.

## 🛠️ Technology Stack

| Category              | Technology                                                          |
| --------------------- | ------------------------------------------------------------------- |
| Programming Language  | C++ (Application: C++20, Collector: C++17)                          |
| Database              | Microsoft SQL Server                                                |
| Database Connectivity | ODBC                                                                |
| Cryptography          | OpenSSL (PBKDF2)                                                    |
| Build System          | MinGW / Makefile                                                    |
| Data Format           | JSON                                                                |
| SIEM Platform         | Wazuh 4.12.0 (manager, indexer, dashboard) with a Windows agent     |
| SIEM Deployment       | Docker (Docker Desktop, official `wazuh-docker` single-node stack)  |
| Detection             | Wazuh custom rules (XML), MITRE ATT&CK mapping                      |
| Operating System      | Windows                                                             |

## 🎯 Core Goal

- Simulate authentication and transaction behavior in a CLI banking environment

- Generate security-related telemetry for logging and monitoring purposes.

- Model session validation and role-based authorization.

- Build a security telemetry pipeline from SQL Server to SIEM.

- Support attack simulation, detection engineering, and SIEM-oriented security analysis.

## 📍 Main Feature

- [x] User registration.
- [x] Login and logout system.
- [x] Session-based authentication (validation/check) before sensitive actions.
- [x] The operations in the user interface include:
    - Password change functionality.
    - Banking transaction simulation (transfer operations).
- [x] Administrative controls (change user/account status).
- [x] Authentication, Activity, Transaction and System Error logging.
- [x] Collect log from Database via Collector and send to Wazuh.
- [x] Wazuh stack running in Docker (manager, indexer, dashboard) with a Windows agent reading the JSON telemetry.
- [x] Custom Wazuh detection rules for failed logins, verified end to end (application -> alert).
- [ ] Brute-force detection rule (`100102`): syntax verified, trigger test pending.
- [ ] Attack simulation scripts and incident reports.

## 🛡️ Detection Engineering

The detection rules live in `Wazuh/rules/minibanking_rules.xml`. The repository is the source of truth; the rules are copied into the Wazuh manager container.

| Rule ID | Level | Detects | MITRE ATT&CK | Status |
| ------- | ----- | ------- | ------------ | ------ |
| 100100 | 0 | Base rule: JSON event with `category = Authentication` (level 0 = no alert, used as a parent) | - | Verified with `wazuh-logtest` |
| 100101 | 5 | Failed login (`detail = WRONG_PASSWORD`) | T1110 Brute Force | Verified end to end: application -> Collector -> agent -> manager -> alert |
| 100102 | 10 | Repeated failed logins (`frequency = 6`, `timeframe = 120`, same `userid`) | T1110 Brute Force | Syntax verified; trigger test pending |

How the rules are validated:

1. `wazuh-logtest` with a real log line: decoder `json` extracts the fields, the expected rule fires.
2. `wazuh-analysisd -t` for the syntax check before restarting the manager.
3. A real failed login in the application produces an alert in `alerts.json` and in the dashboard.

Planned scenarios (each one will get a rule, a simulation script, and a short incident report):

| # | Scenario | Notes |
| - | -------- | ----- |
| 1 | Brute-force login, including a success after repeated failures | In progress (`100101` verified, `100102` pending) |
| 2 | Account takeover chain: login, password change, transfer | Needs a common account field in transfer logs (see Limitations) |
| 3 | Abnormal transfers (bursts, repeated failures, large amounts) | Planned |

See [`Wazuh/README.md`](Wazuh/README.md) for setup, rule loading, verification steps, observations, and troubleshooting.

## 📦 Repository Layout

The repository is organized into independent modules to separate business logic, telemetry processing, shared infrastructure, and SIEM-side detection.

| Module           | Responsibility                                                                                    |
| ---------------- | ------------------------------------------------------------------------------------------------- |
| **Application**  | Banking system implementation, authentication, transactions, and security event generation.       |
| **Collector**    | Incremental log collection, normalization, and JSON telemetry export.                             |
| **Shared**       | Common database, logging, and utility components shared across the project.                       |
| **Banking_logs** | Generated JSON telemetry monitored by the Wazuh Agent.                                            |
| **Wazuh**        | Agent configuration, custom detection rules, and operating notes for the Dockerized Wazuh stack.  |

Each module contains its own documentation describing its architecture and implementation details.

## 🏗️ Architecture Overview

The project follows a modular architecture with separation between:
The project is organized into independent components, each with a distinct responsibility in the security monitoring pipeline.

### 1. 🖥️ Application

Implements the banking system and business logic, including user authentication, authorization, session management, banking transactions, and administrative operations.

The Application generates security events and stores them in SQL Server for later analysis.

Internally, the Application follows a layered architecture consisting of:

- 🖥️ `Interface Layer` – Handles CLI menus, user interaction and screen rendering.
- ⚙️ `Service Layer` – Handles business logic such as authentication, transactions, authorization checks, and session validation.
- 🗄️ `Repository Layer` – Database communication through ODBC.
- 🤝 `Supporting Modules` – Security utilities, logging helper service , input validation, and helper functions.

### 2. 📡 Collector

The Collector is an independent component responsible for building the telemetry pipeline.

Its responsibilities include:

- Collecting security logs from SQL Server.
- Processing logs in batches.
- Normalizing records into structured JSON events.
- Exporting telemetry for SIEM ingestion (Wazuh).

The Collector is intentionally separated from the Application so that telemetry processing can evolve independently from the banking system.

### 3. 📦 Shared

The Shared component provides reusable modules shared by both the Application and the Collector.

It contains:

- Database connection management.
- Common logging utilities.
- Database helper functions.
- Shared error handling.
- File handling utilities.

This separation avoids code duplication while keeping common functionality centralized.

### 4. 🛡️ Wazuh (SIEM side)

The Wazuh folder holds everything that lives on the SIEM side of the pipeline:

- The `<localfile>` configuration that tells the Wazuh Agent which JSON files to read.
- The custom detection rules and their MITRE ATT&CK mapping.
- Setup notes for the Wazuh stack running in Docker, the verification procedure, and troubleshooting.

The Wazuh manager, indexer, and dashboard run in Docker (official `wazuh-docker` single-node deployment, version 4.12.0). The agent runs on Windows next to the application. The Wazuh stack itself is not copied into this repository; it is cloned separately.

## 📐 Project Structure

```text
Mini_Banking_System
|   README.md
|
+---Application
|   |   ip_profile.txt
|   |   Makefile
|   |   README.md
|   |   system.log
|   |
|   +---docs
|   |   |   README.md
|   |   |
|   |   +---erd
|   |   |       erd.png
|   |   |
|   |   +---flowcharts
|   |   |       change_password_flow.png
|   |   |       change_status_user_flow.png
|   |   |       login_flow.png
|   |   |       transfer_flow.png
|   |   |
|   |   \---screenshots
|   |           admin_menu.png
|   |           change_password_success_interface.png
|   |           change_status_user_success_interface.png
|   |           custom_menu.png
|   |           telemetry_logs.png
|   |           transfer_success_interface.png
|   |
|   +---query_sql
|   |       create_user.sql
|   |       query_transaction.sql
|   |
|   +---sql
|   |       Mini_Banking.sql
|   |
|   \---src
|       |   interface.cpp
|       |   interface.h
|       |   main.cpp
|       |
|       +---data
|       |       transaction_information.h
|       |
|       +---entity
|       |       account.cpp
|       |       account.h
|       |       session.cpp
|       |       session.h
|       |       user.cpp
|       |       user.h
|       |
|       +---error
|       |       bussiness_error.h
|       |       layer_error.h
|       |
|       +---logging
|       |       audit_log.cpp
|       |       audit_log.h
|       |
|       +---repository
|       |       account_repository.cpp
|       |       account_repository.h
|       |       user_repository.cpp
|       |       user_repository.h
|       |
|       +---security
|       |       hash.cpp
|       |       hash.h
|       |       random_generation.cpp
|       |       random_generation.h
|       |
|       +---service
|       |       account_service.cpp
|       |       account_service.h
|       |       auth_service.cpp
|       |       auth_service.h
|       |
|       \---utils
|               input_validation.cpp
|               input_validation.h
|               ip_manager.cpp
|               ip_manager.h
|               log_service.cpp
|               log_service.h
|               repository_error_handle.h
|               string_utils.cpp
|               string_utils.h
|
+---Banking_logs
|       activity_log.json
|       authentication_log.json
|       transaction_log.json
|
+---Collector
|   |   collector.log
|   |   main.cpp
|   |   Makefile
|   |
|   +---data
|   |       category_batch.h
|   |       category_log.h
|   |
|   +---docs
|   |   |   README.md
|   |   |
|   |   +---architecture
|   |   |       collector_architecture.png
|   |   |
|   |   +---database
|   |   |       checkpoint_table.png
|   |   |
|   |   +---flowcharts
|   |   |       collector_pipeline.png
|   |   |
|   |   \---screenshots
|   |           activity_log_json_file.png
|   |           authentication_log_json_file.png
|   |           collector_console.png
|   |           transaction_log_json_file.png
|   |
|   +---error
|   |       collector_error_handle.h
|   |
|   +---logging
|   |       audit_logger.cpp
|   |       audit_logger.h
|   |
|   +---normalize
|   |       log_normalizer.cpp
|   |       log_normalizer.h
|   |
|   +---repository
|   |       log_repository.cpp
|   |       log_repository.h
|   |
|   +---service
|   |       collector_service.cpp
|   |       collector_service.h
|   |
|   \---signal
|           signal_manager.cpp
|           signal_manager.h
|
+---Shared
|   |   README.md
|   |
|   +---data
|   |       sql_error.h
|   |
|   +---database
|   |       db_connection.cpp
|   |       db_connection.h
|   |
|   +---error
|   |       database_errors.h
|   |       system_errors.h
|   |
|   +---logging
|   |       system_log.cpp
|   |       system_log.h
|   |
|   \---utils
|           db_helper.cpp
|           db_helper.h
|           file_handle.cpp
|           file_handle.h
|           odbc_helper_error.cpp
|           odbc_helper_error.h
|
\---Wazuh
    |   README.md
    |
    +---agent
    |       localfile.xml
    |
    \---rules
            minibanking_rules.xml
```

Build artifacts (`*.o`, `*.exe`) and editor history are not part of the source tree.

## 🗃️ Database Design

| Table | Responsibility |
| ------------ | ------------------------------------------------ |
| `Users` | Identity management |
| `Accounts` | Banking account data |
| `Roles` | User classification |
| `User_Role` | Intermediate table mapping from users to roles |
| `Auth_Logs` | Store authentication-related information |
| `Transactions` | Transfer Activity |
| `Activity_Logs` | Record user, account activities |
| `User_Security` | Sensitive authentication information |
| `Collector_CheckPoint` | Stores information about the last location where the Collector stopped during the previous read |

## 🔒 Security Concepts

The project includes several security-oriented mechanisms to simulate authentication, authorization, telemetry generation, and detection within a banking environment.
### Implemented Concepts

- Password hashing with PBKDF2 and salt generation.

- Session-based validation/check before sensitive operations.

- Role/state-based authorization through user/account status management.

- Authentication telemetry logging (successful, failed login and multiple state activity).

- Transaction and activity logging.

- Simulated IP address generation for SIEM-oriented analysis.

- System error logging for operational monitoring and debugging.

- Batch log collection from SQL Server and Security event normalization into JSON telemetry.

- Detection rules in Wazuh (rule hierarchy with a base rule and child rules, frequency-based correlation) with MITRE ATT&CK technique mapping.

## 🛠️ Build & Run
### Requirements

- Windows environment
- MSYS2 / MinGW64
- SQL Server
- ODBC Driver for SQL Server (the connection string uses `ODBC Driver 17 for SQL Server`)
- OpenSSL
- Docker Desktop (for the Wazuh stack)
- Wazuh Agent for Windows (do not use an agent newer than the manager)

### 💻 Build Application

```bash
cd Application
mingw32-make
```

### Run

```bash
./application.exe
```

Run it from inside the `Application` folder: it reads `ip_profile.txt` with a relative path.

### 📥 Build Collector

```bash
cd Collector
mingw32-make
```

### Run

```bash
./collector.exe
```

Run it from inside the `Collector` folder: it writes the telemetry to `../Banking_logs`.

### Database Setup

Run the SQL scripts inside:

```text
/Application/sql
```

`Mini_Banking.sql` creates the schema and seeds the base data (roles, a default administrator, and the Collector checkpoints). The statements after the `--Display Table` comment are manual test queries; do not run them as part of the setup (they also reset the Collector checkpoints).

### 🛡️ Wazuh Setup

The Wazuh manager, indexer, and dashboard run in Docker; the agent runs on Windows. The short version:

1. Clone the official `wazuh-docker` repository (tag `v4.12.0`) outside this project, generate the certificates, and run `docker compose up -d` in `single-node`.
2. Add the `<localfile>` blocks from `Wazuh/agent/localfile.xml` to the agent `ossec.conf` (with the path to your `Banking_logs` folder) and restart the agent.
3. Copy `Wazuh/rules/minibanking_rules.xml` into the manager container, check the syntax with `wazuh-analysisd -t`, and restart the manager.

The full step-by-step guide, the verification procedure, and the troubleshooting table are in [`Wazuh/README.md`](Wazuh/README.md).

### ▶️ Run Order

| Step | Action |
| ---- | ------ |
| 1 | Start SQL Server (the database must already be set up) |
| 2 | Start Docker Desktop and the Wazuh stack (`docker compose up -d` in `single-node`) |
| 3 | Make sure the Wazuh agent service is running |
| 4 | Start the Collector from the `Collector` folder |
| 5 | Start the Application from the `Application` folder and generate events |
| 6 | Check the alerts in the Wazuh dashboard |

## 📚 Documentation

| Document | Content |
| -------- | ------- |
| [`Application/README.md`](Application/README.md) | Application architecture and flows |
| [`Collector/docs/README.md`](Collector/docs/README.md) | Collector pipeline, checkpoint design, and screenshots |
| [`Shared/README.md`](Shared/README.md) | Shared modules |
| [`Wazuh/README.md`](Wazuh/README.md) | Wazuh setup, detection rules, observations, and troubleshooting |

## ⚠️ Limitations

❌ Simple CLI interface.

❌ Single-threaded architecture.

❌ No Web/UI Layer for better user interaction.

❌ 1 user <-> 1 account model.

❌ IP generation simulations have many limitations when simulating attack scenarios and lack flexibility.

❌ Local SQL Server deployment.

❌ The code structure may not be clear, but the design is standard, optimized, and as clean as possible.

❌ It doesn't have many features yet, a more realistic bank simulation would provide more exploitable options.

❌ Attacks are simulated by hand; there is no automated simulation script yet.

❌ Only the authentication rules exist so far; transfer and admin scenarios are not covered yet.

❌ Transaction logs carry `from_accountid` and `to_accountid` but no `userid` or `ip_address`, so correlating a login with a later transfer needs one common account field added by the Collector.

❌ The Collector polls the database about every 10 seconds, so events reach Wazuh in bursts. Time-based rules (`timeframe`) may depend on the arrival time rather than the `event_time` of the log (assumed, not yet verified).

❌ Only the Wazuh stack is containerized; the Application and Collector are Windows-only and run natively.

## 🚀 Future Improvements

🔧 Web-based banking interface.

🔧 Multi-threaded telemetry collection.

🔧 Real network telemetry instead of simulated IP generation.

🔧 Real-time event streaming instead of polling.

🔧 Custom Wazuh detection rules for banking attack scenarios. *(In progress: authentication rules done, brute-force trigger test pending.)*

🔧 Attack simulation scripts and incident reports for each detection scenario.

🔧 A common account identifier in all log categories to enable correlation across login, password change, and transfer.

🔧 A replay demo that needs only Docker: feed sample logs to the Wazuh manager and show the resulting alerts.

🔧 Interactive SIEM dashboards and visualizations.

🔧 Multi-agent deployment for distributed environments.

🔧 Docker-based deployment for the complete telemetry pipeline. *(Wazuh stack already runs in Docker; Application and Collector do not.)*

🔧 Additional telemetry sources (Windows Event Logs, Sysmon, Syslog).
