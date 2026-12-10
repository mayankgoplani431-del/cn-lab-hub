// Experiment 4: Error Detection using CRC
//
// Problem Statement:
// Write a program for error detection and correction using CRC.
// Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode.
// File: CRC_Sender.cpp   (run CRC_Receiver FIRST, then this program)
//
// HOW TO COMPILE / RUN (VS Code terminal, PowerShell, inside the Experiment_4 folder):
//     g++ CRC_Sender.cpp -o CRC_Sender.exe -lws2_32
//     .\CRC_Sender.exe                 (receiver on this same PC: 127.0.0.1)
//     .\CRC_Sender.exe 192.168.1.5     (receiver on another PC: give its IP address)
//
// BEGINNER NOTES:
// This is the SENDER (peer 1, the TCP "client"). You type the data bits and the generator bits
// (CRC.cpp style, for example data 100100 and generator 1101).
// The sender appends (generator length - 1) zeros to the data and divides by the generator
// using XOR (binary long division). The remainder is the CRC. Transmitted message = data + CRC.
// You may flip ONE bit on purpose to imitate noise.
//
// PROTOCOL USED OVER TCP (very simple): ONE line of text ending with CR LF ("\r\n"):
//         <generator>:<message bits>        e.g.   1101:100100001
// so the receiver knows which generator to divide by. Server port: 6004.
//
// SOCKET CALLS USED (Berkeley sockets, Windows version = Winsock):
//   WSAStartup() -> socket() -> connect() -> send() -> closesocket() -> WSACleanup()

#include <winsock2.h>   // Winsock: socket(), connect(), send(), closesocket() ...
#include <iostream>     // cin / cout
#include <string>       // string type
#include <cstdlib>      // atoi
using namespace std;

const int PORT = 6004;  // port number of the receiver (must be the same in the receiver)

// Binary long division. Returns the remainder (generator length - 1 bits) of 'bits' / 'generator'.
// Same method as calculateCRC()/checkCRC() in CRC.cpp.
string remainder(string bits, const string &generator)
{
    int g = (int)generator.length();
    for (int i = 0; i <= (int)bits.length() - g; i++)
    {
        if (bits[i] == '1')
        {
            // XOR the generator into the data starting at position i.
            for (int j = 0; j < g; j++)
                bits[i + j] = (bits[i + j] == generator[j]) ? '0' : '1';
        }
    }
    // The last (g - 1) bits are the remainder.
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

// Removes spaces at the start and the end of a string.
string trim(string s)
{
    while (!s.empty() && (s[s.length() - 1] == ' ' || s[s.length() - 1] == '\r')) s.erase(s.length() - 1);
    while (!s.empty() && s[0] == ' ') s.erase(0, 1);
    return s;
}

int main(int argc, char *argv[])
{
    // Receiver address: optional first argument, default 127.0.0.1 = this same PC (loopback).
    string host = "127.0.0.1";
    if (argc > 1)
        host = argv[1];

    cout << "===== CRC SENDER (peer to peer) =====" << endl;

    string data, generator;
    cout << "Enter binary data: ";
    getline(cin, data);
    data = trim(data);
    cout << "Enter binary generator (press Enter for 1101): ";
    getline(cin, generator);
    generator = trim(generator);
    if (generator.length() == 0)
        generator = "1101";   // default generator x^3 + x^2 + 1

    // The generator must be binary, at least 2 bits, and start with 1.
    if (!isBinary(data) || !isBinary(generator) || generator.length() < 2 || generator[0] != '1')
    {
        cout << "Invalid binary data or generator!" << endl;
        return 1;
    }

    // Sender: append zeros, divide, the remainder is the CRC.
    string zeros(generator.length() - 1, '0');
    string crc = remainder(data + zeros, generator);
    string transmitted = data + crc;

    cout << endl;
    cout << "Original Data    : " << data << endl;
    cout << "Generator        : " << generator << endl;
    cout << "CRC              : " << crc << endl;
    cout << "Transmitted Data : " << transmitted << endl;

    // Optionally flip ONE bit to simulate a channel error.
    string answer;
    cout << "Which bit position to flip (1-" << transmitted.length() << ", 0 = none): ";
    getline(cin, answer);
    int pos = atoi(answer.c_str());
    if (pos >= 1 && pos <= (int)transmitted.length())
    {
        // positions count from 1, the string index from 0
        transmitted[pos - 1] = (transmitted[pos - 1] == '0') ? '1' : '0';
        cout << "Bit " << pos << " flipped on purpose -> " << transmitted << endl;
    }

    // Start Winsock (first socket call in every Windows program).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Error: WSAStartup failed." << endl;
        return 1;
    }

    // Create a TCP socket (AF_INET = IPv4, SOCK_STREAM = TCP).
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        cout << "Error: cannot create socket." << endl;
        WSACleanup();
        return 1;
    }

    // Address of the receiver (IP + port); connect() starts the TCP 3-way handshake.
    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);                    // htons = host to network byte order
    server.sin_addr.s_addr = inet_addr(host.c_str()); // "127.0.0.1" -> 32-bit address
    for (int i = 0; i < 8; i++) server.sin_zero[i] = 0;

    if (connect(sock, (sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Cannot connect. Start CRC_Receiver first." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // Send ONE text line: generator, colon, message, CR LF.
    string line = generator + ":" + transmitted;
    string wire = line + "\r\n";
    send(sock, wire.c_str(), (int)wire.length(), 0);
    cout << "Sent: " << line << endl;

    // Close the connection (TCP FIN) and clean up.
    closesocket(sock);
    WSACleanup();
    cout << "Message sent. Connection closed." << endl;
    return 0;
}
