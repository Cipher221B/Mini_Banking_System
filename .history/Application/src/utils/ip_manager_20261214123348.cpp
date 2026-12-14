#include "ip_manager.h"
#include <fstream>
#include <sstream>
using namespace std;

#include <cstdio>
#include <cstring>

string IP_Manager::get_ip_from_file(const string& phone_number)
{
    FILE* f = fopen("ip_profile.txt", "r");
    if (!f)
    {
        return "192.168.1.100";
    }

    char line[256];
    string result_ip = "192.168.1.100";

    while (fgets(line, sizeof(line), f))
    {
        // Xóa ký tự \r và \n ở cuối dòng
        line[strcspn(line, "\r\n")] = 0;

        char* colon = strchr(line, ':');
        if (colon != nullptr)
        {
            *colon = '\0'; // Tách phần trước dấu ':' làm số điện thoại
            if (phone_number == line)
            {
                result_ip = string(colon + 1);
                break;
            }
        }
    }

    fclose(f);
    return result_ip;
}

void IP_Manager::ip_registration(const std::string& phone_number, const std::string& ip_address)
{
    ofstream write("ip_profile.txt", ios::app);
    if(write.is_open())
    {
        write << phone_number << ":" << ip_address << endl;
    }
    else
    {
        cerr << "Error!!! Can't Open File Name: " << "'ip_profile.txt'. Log Failed!!!\n"; 
        cout << "-------------------------------------\n";
        cout << " Press any key to continue...\n";
        cin.ignore(); 
        cin.get();    
        write.close();
        throw Open_File_Error("Can't registration ip to this file: 'ip_profile.txt'.", __FILE__, __LINE__);
    }
    write.close();
}

// string IP_Manager::get_ip_from_file(const string& phone_number)
// {
//     string temp_line;
//     string ip = "";
//     ifstream read("ip_profile.txt");

//     if(read.is_open())
//     {
//         while(getline(read, temp_line))
//         {
//             stringstream ss(temp_line);
//             string f_phone_number;
//             getline(ss, f_phone_number, ':');
//             if(f_phone_number == phone_number)
//             {
//                 getline(ss, ip);
//                 break;
//             }
//         }
//     }
//     else
//     {
        // cerr << "Error!!! Can't Open File Name: 'ip_profile.txt'. Read File Failed!!!\n";
        // cout << "-------------------------------------\n";
        // cout << " Press any key to continue...\n";
        // cin.ignore();  
        // cin.get();   
        // read.close();
        // throw Open_File_Error("Can't get ip from file: 'ip_profile.txt'.", __FILE__, __LINE__);
        
//     }
//     read.close();
//     return ip;
// }


string IP_Manager::get_ip_from_file(const string& phone_number)
{
    fprintf(stderr, "   [IP-1] Bat dau mo file ip_profile.txt\n"); fflush(stderr);
    string temp_line;
    string ip = "";
    ifstream read("ip_profile.txt");

    if(read.is_open())
    {
        fprintf(stderr, "   [IP-2] Mo file thanh cong, bat dau doc tung dong\n"); fflush(stderr);
        while(getline(read, temp_line))
        {
            stringstream ss(temp_line);
            string f_phone_number;
            getline(ss, f_phone_number, ':');
            if(f_phone_number == phone_number)
            {
                getline(ss, ip);
                fprintf(stderr, "   [IP-3] Tim thay IP='%s' (len=%zu)\n", ip.c_str(), ip.size()); fflush(stderr);
                break;
            }
        }
    }
    else
    {
        fprintf(stderr, "   [IP-ERR] KHONG MO DUOC FILE ip_profile.txt!\n"); fflush(stderr);
        cerr << "Error!!! Can't Open File Name: 'ip_profile.txt'. Read File Failed!!!\n";
        cout << "-------------------------------------\n";
        cout << " Press any key to continue...\n";
        cin.ignore();  
        cin.get();   
        read.close();
        throw Open_File_Error("Can't get ip from file: 'ip_profile.txt'.", __FILE__, __LINE__);
    }
    fprintf(stderr, "   [IP-4] Truoc read.close()\n"); fflush(stderr);
    read.close();
    fprintf(stderr, "   [IP-5] Truoc return ip\n"); fflush(stderr);
    return ip;
}

unordered_map<string, string> IP_Manager::get_list_ip_exist()
{
    unordered_map<string, string> list_ip_profile;
    string temp_line, phone_no;
    ifstream read("ip_profile.txt");

    if(read.is_open())
    {
        while(getline(read, temp_line))
        {
            stringstream ss(temp_line);
            getline(ss, phone_no, ':');
            string ip;
            getline(ss, ip);
            list_ip_profile[phone_no] = ip;
        }
    }
    else
    {
        cerr << "Error!!! Can't Open File Name: 'ip_profile.txt'. Read File Failed!!!\n";
        cout << "-------------------------------------\n";
        cout << " Press any key to continue...\n";
        cin.ignore();  
        cin.get();     
        read.close();
        throw Open_File_Error("Can't get list ip from file: 'ip_profile.txt'.", __FILE__, __LINE__);
    }
    read.close();
    return list_ip_profile;

}