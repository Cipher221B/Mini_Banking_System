#include "ip_manager.h"
#include <fstream>
#include <sstream>
using namespace std;

void IP_Manager::ip_registration(const std::string& phone_number, const std::string& ip_address)
{
    ofstream write("ip_profile.txt", ios::app);
    if (!write.is_open())
    {
        cerr << "Error!!! Can't Open File Name: 'ip_profile.txt'. Log Failed!!!\n";
        cout << "-------------------------------------\n";
        cout << " Press any key to continue...\n";
        cin.ignore();
        cin.get();
        throw Open_File_Error("Can't registration ip to this file: 'ip_profile.txt'.", __FILE__, __LINE__);
    }
    write << phone_number << ":" << ip_address << '\n';
}

string IP_Manager::get_ip_from_file(const string& phone_number)
{
    ifstream read("ip_profile.txt");
    if (!read.is_open())
    {
        cerr << "Error!!! Can't Open File Name: 'ip_profile.txt'. Read File Failed!!!\n";
        cout << "-------------------------------------\n";
        cout << " Press any key to continue...\n";
        cin.ignore();
        cin.get();
        throw Open_File_Error("Can't get ip from file: 'ip_profile.txt'.", __FILE__, __LINE__);
    }

    string temp_line;
    string ip = "";
    while (getline(read, temp_line))
    {
        if (!temp_line.empty() && temp_line.back() == '\r')
        {
            temp_line.pop_back();
        }

        stringstream ss(temp_line);
        string f_phone_number;
        if (getline(ss, f_phone_number, ':') && f_phone_number == phone_number)
        {
            getline(ss, ip);
            break;
        }
    }
    return ip;
}

unordered_map<string, string> IP_Manager::get_list_ip_exist()
{
    ifstream read("ip_profile.txt");
    if (!read.is_open())
    {
        cerr << "Error!!! Can't Open File Name: 'ip_profile.txt'. Read File Failed!!!\n";
        cout << "-------------------------------------\n";
        cout << " Press any key to continue...\n";
        cin.ignore();
        cin.get();
        throw Open_File_Error("Can't get list ip from file: 'ip_profile.txt'.", __FILE__, __LINE__);
    }

    unordered_map<string, string> list_ip_profile;
    string temp_line;
    while (getline(read, temp_line))
    {
        if (!temp_line.empty() && temp_line.back() == '\r')
        {
            temp_line.pop_back();
        }

        stringstream ss(temp_line);
        string phone_no, ip;
        if (getline(ss, phone_no, ':') && getline(ss, ip))
        {
            list_ip_profile[phone_no] = ip;
        }
    }
    return list_ip_profile;
}
