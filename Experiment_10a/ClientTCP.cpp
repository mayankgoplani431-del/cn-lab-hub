// Experiment 10a: TCP Berkeley Sockets for Hello Message and File Transfer
//
// Problem Statement:
// To implement client-server communication using TCP Berkeley sockets for exchanging
// a. Hello Message
// File: ClientTCP.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal = PowerShell, inside this folder):
//   Compile :  g++ ClientTCP.cpp -o ClientTCP.exe -lws2_32
//   Run     :  .\ClientTCP.exe                 (server on this same PC, 127.0.0.1)
//              .\ClientTCP.exe 192.168.1.23    (server on another PC: give ITS IP address)
//   Port    :  3310
//
// BEGINNER NOTES:
// Simple TCP 'Hello' chat client. Run ServerTCP FIRST, then this ClientTCP in a second window.
// Type a message (e.g. Hello Server) and press Enter; the server replies. Type 'stop' to end.
//
// OUR SIMPLE PROTOCOL: every message is ONE line of text that ends with a newline character ('\n').
//
// BERKELEY SOCKET CALLS USED BY A TCP CLIENT, in this order:
//   WSAStartup -> socket -> connect -> send / recv ... -> closesocket -> WSACleanup

#include <winsock2.h>   // Windows socket functions
#include <iostream>     // cout / cin
#include <cstring>      // memset
#include <string>       // the string type
using namespace std;

const int PORT = 3310;  // server port; must match the server

// Read ONE text line from the socket (up to the '\n'). Returns false if the other side closed the connection.
bool recvLine(SOCKET s, string &line) {
    line = "";
    char c;
    while (true) {
        int n = recv(s, &c, 1, 0);          // read 1 byte (blocks until it arrives)
        if (n <= 0) return false;           // closed or error
        if (c == '\n') break;               // newline = end of message
        if (c != '\r') line += c;
    }
    return true;
}

// Send ONE text line: the text plus a '\n' at the end.
bool sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    int sent = 0;
    while (sent < (int)msg.size()) {        // send() may send less than asked, so loop
        int n = send(s, msg.c_str() + sent, (int)msg.size() - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

int main(int argc, char *argv[]) {
    // Server address: the first command-line argument, or 127.0.0.1 (this same PC) if none is given.
    string serverIp = (argc > 1) ? argv[1] : "127.0.0.1";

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

    // Fill in the server address: IPv4, the port, and the IP (text -> number with inet_addr; a host name uses gethostbyname).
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

    cout << "Connecting to server at " << serverIp << ":" << PORT << "..." << endl;
    // 3) connect(): dial the server. This performs the TCP 3-way handshake.
    if (connect(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Could not connect to server. Make sure ServerTCP is running on port " << PORT << "." << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }
    cout << "Connected to server successfully!\n" << endl;

    // str = what you typed, str2 = what the server replied.
    string str = "", str2 = "";
    // Repeat until you type 'stop'.
    while (str != "stop") {
        // Read a line typed on the keyboard.
        if (!getline(cin, str)) break;
        // Send that line to the server.
        if (!sendLine(s, str)) {
            cout << "Connection lost." << endl;
            break;
        }
        // Wait for the server's reply and display it.
        if (!recvLine(s, str2)) {
            cout << "Connection lost." << endl;
            break;
        }
        cout << "Server says: " << str2 << endl;
    }

    // Close the connection (sends the TCP FIN) and shut Winsock down.
    closesocket(s);
    WSACleanup();
    return 0;
}
