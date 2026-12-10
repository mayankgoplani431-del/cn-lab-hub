// Experiment 4: Error Detection using CRC
//
// Problem Statement:
// Write a program for error detection and correction using CRC.
// Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode.
// File: CRC_Receiver.cpp   (run this FIRST, then CRC_Sender)
//
// HOW TO COMPILE / RUN (VS Code terminal, PowerShell, inside the Experiment_4 folder):
//     g++ CRC_Receiver.cpp -o CRC_Receiver.exe -lws2_32
//     .\CRC_Receiver.exe
//
// BEGINNER NOTES:
// This is the RECEIVER (peer 2, the TCP "server"). It listens on port 6004 and reads lines
// (each ends with CR LF) of the form
//         <generator>:<message bits>        e.g.   1101:100100001
// It divides the whole message (data + CRC) by the generator using XOR long division.
// Remainder all zeros -> NO ERROR DETECTED. Any 1 in the remainder -> ERROR DETECTED.
// CRC only DETECTS errors; it does not say which bit is wrong (the receiver would ask for a resend).
//
// SOCKET CALLS USED (Berkeley sockets, Windows version = Winsock):
//   WSAStartup() -> socket() -> bind() -> listen() -> accept() -> recv() -> closesocket() -> WSACleanup()

#include <winsock2.h>   // Winsock: socket(), bind(), listen(), accept(), recv() ...
#include <iostream>     // cout
#include <string>       // string type
using namespace std;

const int PORT = 6004;  // port to listen on (the sender uses the same one)

// Binary long division, returns the remainder (generator length - 1 bits).
string remainder(string bits, const string &generator)
{
    int g = (int)generator.length();
    for (int i = 0; i <= (int)bits.length() - g; i++)
    {
        if (bits[i] == '1')
        {
            for (int j = 0; j < g; j++)
                bits[i + j] = (bits[i + j] == generator[j]) ? '0' : '1';
        }
    }
    return bits.substr(bits.length() - g + 1);
}

// True if the text is not empty and has only 0s and 1s.
bool isBinary(const string &s)
{
    if (s.empty()) return false;
    for (size_t i = 0; i < s.length(); i++)
        if (s[i] != '0' && s[i] != '1') return false;
    return true;
}

// True if every character of s is '0'.
bool allZeros(const string &s)
{
    for (size_t i = 0; i < s.length(); i++)
        if (s[i] != '0') return false;
    return true;
}

// Handles one received line "<generator>:<message>".
void processLine(const string &line)
{
    cout << endl;
    cout << "Received line    : " << line << endl;

    // Split "<generator>:<message>" at the colon.
    size_t colon = line.find(':');
    bool ok = (colon != string::npos);
    string generator, message;
    if (ok)
    {
        generator = line.substr(0, colon);
        message = line.substr(colon + 1);
        ok = isBinary(generator) && isBinary(message) && generator[0] == '1'
             && generator.length() >= 2 && message.length() >= generator.length();
    }
    if (!ok)
    {
        cout << "Invalid message. Skipped." << endl;
        return;
    }

    string rem = remainder(message, generator);
    cout << "Generator        : " << generator << endl;
    cout << "Received message : " << message << endl;
    cout << "Remainder        : " << rem << endl;
    if (allZeros(rem))
    {
        cout << "Status           : NO ERROR DETECTED" << endl;
        // The data is the message without the last (generator length - 1) CRC bits.
        cout << "Data             : "
             << message.substr(0, message.length() - generator.length() + 1) << endl;
    }
    else
    {
        cout << "Status           : ERROR DETECTED" << endl;
    }
}

int main()
{
    cout << "===== CRC RECEIVER (peer to peer) =====" << endl;

    // Start Winsock (first socket call in every Windows program).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Error: WSAStartup failed." << endl;
        return 1;
    }

    // Create the listening socket (IPv4, TCP).
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET)
    {
        cout << "Error: cannot create socket." << endl;
        WSACleanup();
        return 1;
    }

    // SO_REUSEADDR: the port can be used again immediately after the program ends.
    int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));

    // bind(): attach the socket to port 6004 on all network cards of this PC.
    sockaddr_in me;
    me.sin_family = AF_INET;
    me.sin_port = htons(PORT);
    me.sin_addr.s_addr = htonl(INADDR_ANY);
    for (int i = 0; i < 8; i++) me.sin_zero[i] = 0;

    if (bind(listener, (sockaddr *)&me, sizeof(me)) == SOCKET_ERROR)
    {
        cout << "Error: cannot bind to port " << PORT
             << " (is an old receiver still running?)." << endl;
        closesocket(listener);
        WSACleanup();
        return 1;
    }

    // listen(): open the 'door'; at most 1 waiting connection is queued.
    if (listen(listener, 1) == SOCKET_ERROR)
    {
        cout << "Error: listen failed." << endl;
        closesocket(listener);
        WSACleanup();
        return 1;
    }
    cout << "Receiver is listening on port " << PORT << "..." << endl;

    // accept(): wait here until the sender connects; returns a NEW socket for that sender.
    sockaddr_in peer;
    int peerLen = sizeof(peer);
    SOCKET conn = accept(listener, (sockaddr *)&peer, &peerLen);
    if (conn == INVALID_SOCKET)
    {
        cout << "Error: accept failed." << endl;
        closesocket(listener);
        WSACleanup();
        return 1;
    }
    cout << "Sender connected: " << inet_ntoa(peer.sin_addr) << endl;

    string pending = "";     // bytes received but not yet a complete line
    char buffer[256];

    // recv() returns the number of bytes received, 0 when the sender closed, <0 on error.
    // TCP is a byte stream, so we collect bytes in 'pending' and cut out a line at each '\n'.
    int n;
    while ((n = recv(conn, buffer, sizeof(buffer), 0)) > 0)
    {
        pending.append(buffer, n);
        size_t nl;
        while ((nl = pending.find('\n')) != string::npos)
        {
            string line = pending.substr(0, nl);
            pending.erase(0, nl + 1);
            while (!line.empty() && (line[line.length() - 1] == '\r' || line[line.length() - 1] == ' '))
                line.erase(line.length() - 1);
            while (!line.empty() && line[0] == ' ')
                line.erase(0, 1);
            processLine(line);
        }
    }

    cout << endl;
    cout << "Sender closed the connection." << endl;

    closesocket(conn);
    closesocket(listener);
    WSACleanup();
    return 0;
}
