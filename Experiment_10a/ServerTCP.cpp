// Experiment 10a: TCP Berkeley Sockets for Hello Message and File Transfer
//
// Problem Statement:
// To implement client-server communication using TCP Berkeley sockets for exchanging
// a. Hello Message
// File: ServerTCP.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal = PowerShell, inside this folder):
//   Compile :  g++ ServerTCP.cpp -o ServerTCP.exe -lws2_32
//   Run     :  .\ServerTCP.exe          (start the SERVER FIRST, then ClientTCP in a second terminal)
//   Port    :  3310
//
// BEGINNER NOTES:
// Simple TCP client/server 'Hello' chat. TCP is connection oriented: the client connects, then both sides exchange messages.
// Run order: 1) start ServerTCP FIRST (it waits for the client)  2) start ClientTCP in a second window.
// Type 'Hello Server' in the client, the server shows it; type a reply on the server. Type 'stop' on the client to end.
//
// OUR SIMPLE PROTOCOL: every message is ONE line of text that ends with a newline character ('\n').
// So "Hello Server" travels as the 13 bytes  "Hello Server\n". The receiver reads byte by byte until it sees '\n'.
// (TCP is only a stream of bytes; the '\n' tells the receiver where one message ends.)
//
// BERKELEY SOCKET CALLS USED BY A TCP SERVER, in this order:
//   WSAStartup -> socket -> bind -> listen -> accept -> recv / send ... -> closesocket -> WSACleanup

#include <winsock2.h>   // Windows socket functions: socket, bind, listen, accept, send, recv ...
#include <iostream>     // cout / cin (screen and keyboard)
#include <cstring>      // memset
#include <string>       // the string type
using namespace std;

const int PORT = 3310;  // the port the server listens on (the client must use the same number)

// Read ONE text line from the socket (up to the '\n'). Returns false if the other side closed the connection.
bool recvLine(SOCKET s, string &line) {
    line = "";
    char c;
    while (true) {
        int n = recv(s, &c, 1, 0);          // read exactly 1 byte (blocks until a byte arrives)
        if (n <= 0) return false;           // 0 = connection closed, negative = error
        if (c == '\n') break;               // newline = end of this message
        if (c != '\r') line += c;           // ignore a possible carriage return
    }
    return true;
}

// Send ONE text line: the text plus a '\n' at the end.
bool sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    int sent = 0;
    while (sent < (int)msg.size()) {        // send() may send fewer bytes than asked, so loop
        int n = send(s, msg.c_str() + sent, (int)msg.size() - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

int main() {
    // 1) Start Winsock (needed once at the beginning of every Windows socket program).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    // 2) socket(): create a TCP socket (AF_INET = IPv4, SOCK_STREAM = TCP).
    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        cout << "socket() failed, error " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    // Allow the port to be used again immediately after the program ends.
    int yes = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    // 3) bind(): attach the socket to port 3310 on ALL network cards of this PC (INADDR_ANY = 0.0.0.0).
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));         // clear the structure first (all fields = 0)
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);            // htons = convert the port to network byte order
    if (bind(listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind error: port " << PORT << " is already in use (close the old server). Error " << WSAGetLastError() << endl;
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    // 4) listen(): start waiting for clients (queue of up to 5 waiting calls).
    listen(listenSock, 5);
    cout << "=================================================" << endl;
    cout << "          TCP HELLO CHAT SERVER (port " << PORT << ")" << endl;
    cout << "=================================================" << endl;
    cout << "Server listening on port " << PORT << "..." << endl;
    cout << "Waiting for client connection...\n" << endl;

    // 5) accept(): BLOCKS until a client connects (the TCP 3-way handshake). 'client' = the connection to that client.
    SOCKET client = accept(listenSock, NULL, NULL);
    if (client == INVALID_SOCKET) {
        cout << "accept() failed, error " << WSAGetLastError() << endl;
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }
    cout << "Client connected.\n" << endl;

    // str = message from the client, str2 = reply typed on the server keyboard.
    string str = "", str2 = "";
    // Keep chatting until the client sends the word 'stop'.
    while (str != "stop") {
        // Wait for a text line from the client.
        if (!recvLine(client, str)) {
            cout << "Connection lost." << endl;
            break;
        }
        // Show the client's message.
        cout << "client says: " << str << endl;
        // Read the reply you type on the server keyboard.
        if (!getline(cin, str2)) break;
        // Send the reply to the client over TCP.
        sendLine(client, str2);
    }

    // Close the connection and the listening socket (this sends the TCP FIN), then shut Winsock down.
    closesocket(client);
    closesocket(listenSock);
    WSACleanup();
    return 0;
}
