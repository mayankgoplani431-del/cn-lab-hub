// Experiment 16: DNS Lookup Program
//
// Problem Statement:
// To develop a program that resolves a domain name to its IP address and performs reverse lookup from an IP
// address to a hostname.
// File: DnsLookup.cpp
//
// BEGINNER NOTES:
// DNS (Domain Name System) turns names like google.com into IP addresses and back. No server program is
// needed here; the program asks your computer's DNS resolver (through Winsock). An internet connection is required.
//   Forward lookup : getaddrinfo()  - name -> IP address(es)
//   Reverse lookup : getnameinfo()  - IP address -> name (DNS PTR query)
//
// HOW TO COMPILE (PowerShell / VS Code terminal, inside this folder):
//     g++ DnsLookup.cpp -o DnsLookup.exe -lws2_32
// HOW TO RUN:
//     .\DnsLookup.exe
// Then choose 1 and type google.com, or choose 2 and type 8.8.8.8.

// getaddrinfo / getnameinfo need Windows XP level declarations in old MinGW: define this BEFORE the includes.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501
#endif
#include <winsock2.h>   // Winsock basics (WSAStartup, inet_addr ...)
#include <ws2tcpip.h>   // getaddrinfo(), getnameinfo(), addrinfo
#include <iostream>     // cin / cout
#include <string>
using namespace std;

// Remove spaces at both ends of a string.
string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Task 1: Convert Domain / URL -> IP Address (Forward Lookup)
// Forward lookup: the computer sends a DNS query to its DNS server and gets the IP address(es).
void resolveDomainToIp(const string& domain) {
    cout << "Resolving..." << endl;
    // hints = what kind of answer we want: IPv4 addresses only (use AF_UNSPEC to get IPv6 too), stream sockets
    // (only so that each address is listed once).
    addrinfo hints;
    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* result = NULL;
    // getaddrinfo() asks DNS and returns a linked list of ALL addresses (a site can have several).
    if (domain.empty() || getaddrinfo(domain.c_str(), NULL, &hints, &result) != 0) {
        // DNS could not find the name: wrong name or no internet.
        cout << "\n[Error] Unable to resolve host domain: " << domain << endl;
        cout << "Please check if the URL is correct or if you are connected to the Internet." << endl;
        return;
    }

    cout << "\n[Result] IP Addresses associated with '" << domain << "':" << endl;
    // Walk through the linked list and print each address.
    for (addrinfo* p = result; p != NULL; p = p->ai_next) {
        char ipText[NI_MAXHOST];
        // NI_NUMERICHOST = give the address as numbers, do not look up a name.
        if (getnameinfo(p->ai_addr, (socklen_t)p->ai_addrlen, ipText, sizeof(ipText),
                        NULL, 0, NI_NUMERICHOST) == 0) {
            cout << " -> " << ipText << endl;
        }
    }
    freeaddrinfo(result);   // free the list
}

// Task 2: Convert IP Address -> Domain Name / Host (Reverse Lookup)
// Reverse lookup: asks DNS (PTR record) which host name belongs to the IP.
void resolveIpToDomain(const string& ipStr) {
    cout << "Resolving..." << endl;
    // Convert the IP text (e.g. "8.8.8.8") into a number. INADDR_NONE = not a valid IPv4 address.
    unsigned long ip = inet_addr(ipStr.c_str());
    if (ipStr.empty() || ip == INADDR_NONE) {
        // The text was not a valid IP address.
        cout << "\n[Error] Invalid IP address format provided: " << ipStr << endl;
        return;
    }

    // Fill a socket address structure with that IP.
    sockaddr_in sa;
    ZeroMemory(&sa, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = ip;

    char hostName[NI_MAXHOST];
    // getnameinfo() performs the reverse DNS query. NI_NAMEREQD = fail if there is no name.
    if (getnameinfo((sockaddr*)&sa, sizeof(sa), hostName, sizeof(hostName),
                    NULL, 0, NI_NAMEREQD) != 0) {
        // No reverse record exists for this IP.
        cout << "\n[Result] No registered domain name found for IP: " << ipStr << endl;
    } else {
        cout << "\n[Result] Canonical Domain Name for IP '" << ipStr << "':" << endl;
        cout << " -> " << hostName << endl;
    }
}

// Program starts here.
int main() {
    // Start Winsock (needed before any DNS / socket call).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }

    cout << "=============================================" << endl;
    cout << "          DOMAIN NAME SYSTEM (DNS) UTILITY   " << endl;
    cout << "=============================================" << endl;

    // Menu loop: repeat until the user chooses Exit.
    while (true) {
        cout << "\nSelect an option:" << endl;
        cout << "1. Forward Lookup (Domain Name -> IP Address)" << endl;
        cout << "2. Reverse Lookup (IP Address -> Domain Name)" << endl;
        cout << "3. Exit" << endl;
        cout << "Enter choice (1-3): ";

        // Read the user's menu choice (stop if the input ends).
        string line;
        if (!getline(cin, line)) break;
        string choice = trim(line);

        // Exit option: leave the loop.
        if (choice == "3" || choice == "exit" || choice == "EXIT" || choice == "Exit") {
            cout << "Exiting DNS Utility. Goodbye!" << endl;
            break;
        }

        if (choice == "1") {
            // Forward lookup: ask for a domain name such as google.com.
            cout << "Enter URL / Domain Name (e.g., google.com): ";
            getline(cin, line);
            resolveDomainToIp(trim(line));
        } else if (choice == "2") {
            // Reverse lookup: ask for an IP address such as 8.8.8.8.
            cout << "Enter IP Address (e.g., 8.8.8.8): ";
            getline(cin, line);
            resolveIpToDomain(trim(line));
        } else {
            // Any other input is invalid.
            cout << "Invalid selection. Please enter 1, 2, or 3." << endl;
        }
        cout << "---------------------------------------------" << endl;
    }

    WSACleanup();
    return 0;
}
