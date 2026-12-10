// Experiment 11b: TCP Socket Programming for Arithmetic and Trigonometric Calculator
//
// Problem Statement:
// To develop a client-server calculator using TCP sockets that performs arithmetic and trigonometric operations
// based on client requests.
// b. Trignometric Calculator
// File: ClientTCP.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal = PowerShell, inside this folder):
//   Compile :  g++ ClientTCP.cpp -o ClientTCP.exe -lws2_32
//   Run     :  .\ClientTCP.exe                 (server on this same PC, 127.0.0.1)
//              .\ClientTCP.exe 192.168.1.23    (server on another PC: give ITS IP address)
//   Port    :  3313
//
// BEGINNER NOTES:
// TCP trigonometric calculator CLIENT: you type a request, it is sent to the server, the server calculates and sends the result back.
// Run order: start ServerTCP FIRST (in one window), then run this ClientTCP in a second window.
// Example input: sin 30   or   cos 45   or   sin 1.57 rad   Type 'stop' to quit.
//
// OUR SIMPLE PROTOCOL: every request and every answer is ONE line of text that ends with a newline character ('\n').
//
// BERKELEY SOCKET CALLS USED BY A TCP CLIENT, in this order:
//   WSAStartup -> socket -> connect -> send / recv ... -> closesocket -> WSACleanup

#include <winsock2.h>   // Windows socket functions
#include <iostream>     // cout / cin
#include <cstring>      // memset
#include <string>       // string
using namespace std;

const int PORT = 3313;  // server port; must match the server

// Read ONE text line from the socket (up to '\n'). Returns false if the other side closed the connection.
bool recvLine(SOCKET s, string &line) {
    line = "";
    char c;
    while (true) {
        int n = recv(s, &c, 1, 0);
        if (n <= 0) return false;
        if (c == '\n') break;
        if (c != '\r') line += c;
    }
    return true;
}

// Send ONE text line (text + '\n'). send() may send less than asked, so loop.
bool sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    int sent = 0;
    while (sent < (int)msg.size()) {
        int n = send(s, msg.c_str() + sent, (int)msg.size() - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

// Remove spaces at both ends of a string.
string trim(const string &t) {
    size_t a = t.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = t.find_last_not_of(" \t\r\n");
    return t.substr(a, b - a + 1);
}

// Lower-case copy of a string.
string toLower(string t) {
    for (size_t i = 0; i < t.size(); i++) t[i] = (char)tolower((unsigned char)t[i]);
    return t;
}

int main(int argc, char *argv[]) {
    // Server address: first command-line argument, or 127.0.0.1 (this same PC).
    string serverIp = (argc > 1) ? argv[1] : "127.0.0.1";

    cout << "=================================================" << endl;
    cout << "      TRIGONOMETRIC CALCULATOR CLIENT (TCP)" << endl;
    cout << "=================================================" << endl;
    cout << "Connecting to server at " << serverIp << ":" << PORT << "..." << endl;

    // 1) Start Winsock.
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }
    // 2) socket(): create a TCP socket.
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        cout << "socket() failed, error " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    // Server address (IP text -> number; host names are resolved with gethostbyname).
    sockaddr_in server;
    memset(&server, 0, sizeof(server));     // clear the structure first (all fields = 0)
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr(serverIp.c_str());
    if (server.sin_addr.s_addr == INADDR_NONE) {
        hostent *h = gethostbyname(serverIp.c_str());
        if (h == NULL) {
            cout << "Bad server address: " << serverIp << endl;
            closesocket(s);
            WSACleanup();
            return 1;
        }
        server.sin_addr = *(in_addr*)h->h_addr_list[0];
    }

    // 3) connect(): TCP 3-way handshake with the server.
    if (connect(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Could not connect to server. Make sure ServerTCP is running on port " << PORT << "." << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }
    cout << "Connected to server successfully!\n" << endl;

    cout << "Usage examples:" << endl;
    cout << "  - Degrees: 'sin 30', 'cos 45', 'tan 60', 'cot 45', 'sec 60', 'cosec 30'" << endl;
    cout << "  - Radians: 'sin 1.57 rad', 'cos 3.14 rad'" << endl;
    cout << "Type 'stop' to exit.\n" << endl;

    // Repeat until you type 'stop'.
    while (true) {
        cout << "Enter Trig Request (e.g. 'sin 30'): ";
        // Read a request such as 'sin 30' (end of input = same as 'stop').
        string str;
        if (!getline(cin, str)) str = "stop";

        // Ignore empty input and ask again.
        str = trim(str);
        if (str.empty()) continue;

        // Send the request to the server as one text line.
        sendLine(s, str);

        // 'stop' ends the session after informing the server.
        if (toLower(str) == "stop") {
            cout << "\nExiting trigonometric calculator client..." << endl;
            // Wait until the server has closed its side (recv returns 0), then we close ours: a clean TCP close.
            char dummy;
            recv(s, &dummy, 1, 0);
            break;
        }

        // Wait for the server's result and show it.
        string str2;
        if (!recvLine(s, str2)) {
            cout << "Client Error: connection to the server was lost." << endl;
            break;
        }
        cout << "Server Result: " << str2 << "\n" << endl;
    }

    // Close the connection and shut Winsock down.
    closesocket(s);
    WSACleanup();
    cout << "Connection closed." << endl;
    return 0;
}
