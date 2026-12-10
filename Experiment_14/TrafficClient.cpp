// Experiment 14: Analysis of Ethernet, IP, TCP, and UDP Packet Formats
//
// Problem Statement:
// To capture and analyze Ethernet, IP, TCP, and UDP packet formats using Wireshark or Fiddler in wired or
// wireless networks.
// File: TrafficClient.cpp
//
// BEGINNER NOTES:
// This is the CLIENT half. It sends one TCP message (port 65432) and one UDP message (port 65433) to
// TrafficServer so that Wireshark can capture them. Run TrafficServer FIRST, then this TrafficClient.
// The server address is an OPTIONAL command-line argument (default 127.0.0.1 = this same PC).
//
// PROTOCOL USED: the TCP message is one text line ending with CR LF (2 bytes); the UDP message is
// plain text with no line ending.
//
// HOW TO COMPILE (PowerShell / VS Code terminal, inside this folder):
//     g++ TrafficClient.cpp -o TrafficClient.exe -lws2_32
// HOW TO RUN:
//     .\TrafficClient.exe                  (server on the same PC)
//     .\TrafficClient.exe 192.168.1.5      (server on another PC with this IP)

#include <winsock2.h>   // Winsock: socket(), connect(), send(), sendto() ...
#include <iostream>     // cout / cerr
#include <string>
using namespace std;

const int TCP_TARGET_PORT = 65432;   // TCP port of the server (must match TrafficServer)
const int UDP_TARGET_PORT = 65433;   // UDP port of the server (must match TrafficServer)

int main(int argc, char* argv[]) {
    // Where to send: first argument if given, else 127.0.0.1 (loopback = this same PC).
    string host = (argc > 1) ? argv[1] : "127.0.0.1";

    // Start Winsock.
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cerr << "WSAStartup failed" << endl;
        return 1;
    }
    cout << "[Client] Initializing packet generation sequence..." << endl;

    // Build the destination address once (IP text -> number).
    unsigned long ip = inet_addr(host.c_str());
    if (ip == INADDR_NONE) {
        cerr << "Client Execution Failure: '" << host << "' is not a valid IP address" << endl;
        WSACleanup();
        return 1;
    }
    sockaddr_in server;
    ZeroMemory(&server, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = ip;

    // STEP A: TCP connection and one message
    cout << "[Client] Establishing connection stream to port " << TCP_TARGET_PORT << endl;
    SOCKET tcpSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    server.sin_port = htons(TCP_TARGET_PORT);
    // connect() performs the 3-way handshake: SYN, SYN-ACK, ACK.
    if (connect(tcpSock, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cerr << "Client Execution Failure: Connection refused or unreachable (error "
             << WSAGetLastError() << "). Is TrafficServer running?" << endl;
        closesocket(tcpSock);
        WSACleanup();
        return 1;
    }
    // Send one line of text + CR LF: this is the TCP data packet ([PSH, ACK], 31 bytes).
    string line = "ANALYSIS_OF_TCP_PACKET_FORMAT\r\n";
    send(tcpSock, line.c_str(), (int)line.size(), 0);
    // closesocket() ends the connection (FIN packets).
    closesocket(tcpSock);

    // Wait 0.8 s so the TCP and UDP packets are easy to tell apart in Wireshark.
    Sleep(800);

    // STEP B: one UDP datagram. No handshake, no connection.
    cout << "[Client] Dispatching datagram envelope to port " << UDP_TARGET_PORT << endl;
    SOCKET udpSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    server.sin_port = htons(UDP_TARGET_PORT);
    string payload = "ANALYSIS_OF_UDP_PACKET_FORMAT";   // 29 bytes, no newline
    // sendto() sends the single UDP datagram (data, length, destination IP and port).
    if (sendto(udpSock, payload.c_str(), (int)payload.size(), 0,
               (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cerr << "Client Execution Failure: sendto() error " << WSAGetLastError() << endl;
    }
    closesocket(udpSock);

    cout << "[Client] Traffic generation pipeline completed execution." << endl;
    WSACleanup();
    return 0;
}
