// Experiment 14: Analysis of Ethernet, IP, TCP, and UDP Packet Formats
//
// Problem Statement:
// To capture and analyze Ethernet, IP, TCP, and UDP packet formats using Wireshark or Fiddler in wired or
// wireless networks.
// File: TrafficServer.cpp
//
// BEGINNER NOTES:
// Purpose: generate one TCP conversation and one UDP datagram so you can capture them in Wireshark
// and study the Ethernet, IP, TCP and UDP headers. This is the SERVER half; TrafficClient is the other half.
// The server listens on TCP port 65432 AND UDP port 65433 at the same time. It uses TWO threads
// (CreateThread, the Windows way): thread 1 handles TCP, thread 2 handles UDP.
//
// PROTOCOL USED (very simple): the TCP client sends ONE line of text ending with CR LF
// ("\r\n", 2 bytes). The UDP client sends ONE datagram of plain text with no line ending.
//
// Run order: 1) start Wireshark capture (loopback adapter)  2) run TrafficServer FIRST
//            3) run TrafficClient in a second terminal.
//
// HOW TO COMPILE (PowerShell / VS Code terminal, inside this folder):
//     g++ TrafficServer.cpp -o TrafficServer.exe -lws2_32
// HOW TO RUN:
//     .\TrafficServer.exe
//
// Socket calls used (Berkeley sockets, Windows version = Winsock):
//   WSAStartup()  start Winsock          socket()   create a socket
//   bind()        attach to a port       listen()   mark as TCP server
//   accept()      wait for a TCP client  recv()     read TCP data
//   recvfrom()    read a UDP datagram    closesocket()  close   WSACleanup()  stop Winsock

#include <winsock2.h>   // Winsock: socket(), bind(), listen(), accept(), recv() ...
#include <windows.h>    // CreateThread, WaitForSingleObject
#include <iostream>     // cout / cerr
using namespace std;

const int TCP_PORT = 65432;   // TCP port number the server listens on
const int UDP_PORT = 65433;   // UDP port number the server listens on

// Thread 1: the TCP server engine. 'param' is not used.
DWORD WINAPI tcpEngine(LPVOID param) {
    // Create a TCP socket (SOCK_STREAM = TCP).
    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        cerr << "TCP Server Exception: socket() failed, error " << WSAGetLastError() << endl;
        return 1;
    }
    // Allow the port to be used again immediately after the program ends.
    int yes = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    // Describe the local address: any local IP address, port 65432.
    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(TCP_PORT);   // htons = host to network byte order

    // bind() attaches the socket to the port; listen() makes it a server socket.
    if (bind(listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR ||
        listen(listenSock, 1) == SOCKET_ERROR) {
        cerr << "TCP Server Exception: cannot bind/listen on port " << TCP_PORT
             << " (error " << WSAGetLastError() << "). Is another server already running?" << endl;
        closesocket(listenSock);
        return 1;
    }
    cout << "[Server] TCP Socket bound to port " << TCP_PORT << ". Awaiting handshake..." << endl;

    // accept() BLOCKS until the client connects. The TCP 3-way handshake (SYN, SYN-ACK, ACK)
    // appears in Wireshark here.
    SOCKET conn = accept(listenSock, NULL, NULL);
    if (conn == INVALID_SOCKET) {
        cerr << "TCP Server Exception: accept() failed, error " << WSAGetLastError() << endl;
        closesocket(listenSock);
        return 1;
    }

    // Read the client's message line (the TCP data packet in Wireshark).
    // We keep reading until the CR LF at the end of the line (or the client closes).
    char buf[1024];
    int total = 0;
    while (total < (int)sizeof(buf) - 1) {
        int n = recv(conn, buf + total, sizeof(buf) - 1 - total, 0);
        if (n <= 0) break;                       // 0 = client closed, <0 = error
        total += n;
        if (buf[total - 1] == '\n') break;       // end of the line reached
    }

    // Close the connection (FIN packets in Wireshark).
    closesocket(conn);
    closesocket(listenSock);
    cout << "[Server] TCP transaction completed successfully." << endl;
    return 0;
}

// Thread 2: the UDP server engine. UDP has no handshake and no connection.
DWORD WINAPI udpEngine(LPVOID param) {
    // Create a UDP socket (SOCK_DGRAM = UDP).
    SOCKET udpSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (udpSock == INVALID_SOCKET) {
        cerr << "UDP Server Exception: socket() failed, error " << WSAGetLastError() << endl;
        return 1;
    }
    int yes = 1;
    setsockopt(udpSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(UDP_PORT);

    // bind() attaches the UDP socket to port 65433 (no listen/accept for UDP).
    if (bind(udpSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cerr << "UDP Server Exception: cannot bind to port " << UDP_PORT
             << " (error " << WSAGetLastError() << ")." << endl;
        closesocket(udpSock);
        return 1;
    }
    cout << "[Server] UDP Socket bound to port " << UDP_PORT << ". Awaiting datagram..." << endl;

    // recvfrom() BLOCKS until one UDP datagram arrives.
    char buf[1024];
    sockaddr_in from;
    int fromLen = sizeof(from);
    int n = recvfrom(udpSock, buf, sizeof(buf), 0, (sockaddr*)&from, &fromLen);
    if (n == SOCKET_ERROR) {
        cerr << "UDP Server Exception: recvfrom() failed, error " << WSAGetLastError() << endl;
    } else {
        cout << "[Server] UDP packet received cleanly." << endl;
    }
    closesocket(udpSock);
    return 0;
}

int main() {
    // Start Winsock (version 2.2). Must be the first socket call.
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "WSAStartup failed" << endl;
        return 1;
    }
    cout << "[Server] Initializing background listener sockets..." << endl;

    // Start the two threads so TCP and UDP wait at the same time.
    HANDLE threads[2];
    threads[0] = CreateThread(NULL, 0, tcpEngine, NULL, 0, NULL);
    Sleep(200);   // tiny pause so the TCP message is printed before the UDP one
    threads[1] = CreateThread(NULL, 0, udpEngine, NULL, 0, NULL);

    // Wait here until both threads have finished, then clean up.
    WaitForMultipleObjects(2, threads, TRUE, INFINITE);
    CloseHandle(threads[0]);
    CloseHandle(threads[1]);
    WSACleanup();
    return 0;
}
