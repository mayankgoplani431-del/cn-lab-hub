// Experiment 3: Error Detection and Correction Using Hamming Code
//
// Problem Statement:
// Write a program for error detection and correction for 7/8-bit ASCII codes using Hamming code.
// Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode.
// File: Hamming_Sender.cpp   (run Hamming_Receiver FIRST, then this program)
//
// HOW TO COMPILE / RUN (VS Code terminal, PowerShell, inside the Experiment_3 folder):
//     g++ Hamming_Sender.cpp -o Hamming_Sender.exe -lws2_32
//     .\Hamming_Sender.exe                 (receiver on this same PC: 127.0.0.1)
//     .\Hamming_Sender.exe 192.168.1.5     (receiver on another PC: give its IP address)
//
// BEGINNER NOTES:
// This is the SENDER (peer 1, the TCP "client"). You type some text. Every character has a
// 7-bit ASCII code (for example 'A' = 65 = 1000001). Each 7-bit code is turned into an 11-bit
// Hamming code word (4 parity bits p1,p2,p4,p8 are added at positions 1,2,4,8, even parity).
// Layout (same as HammingCode.cpp):  p1 p2 d0 p4 d1 d2 d3 p8 d4 d5 d6
// You may flip ONE bit of ONE code word on purpose to imitate noise on the channel.
//
// PROTOCOL USED OVER TCP (very simple): every code word is sent as one line of text,
// the 11 characters '0'/'1' followed by CR LF ("\r\n"), for example   00100001001\r\n
// so one code word = 13 bytes. The receiver reads line by line.
// Server port: 6003. Wireshark can capture these packets on the loopback adapter.
//
// SOCKET CALLS USED (Berkeley sockets, Windows version = Winsock):
//   WSAStartup() -> socket() -> connect() -> send() -> closesocket() -> WSACleanup()

#include <winsock2.h>   // Winsock: socket(), connect(), send(), closesocket() ...
#include <iostream>     // cin / cout
#include <string>       // string type
#include <cstdlib>      // atoi
using namespace std;

const int PORT = 6003;  // port number of the receiver (must be the same in the receiver)

// Even parity of four bits (XOR): 1 if the number of 1s is odd, else 0.
int parity(int a, int b, int c, int d)
{
    return a ^ b ^ c ^ d;
}

// Builds the 11-bit Hamming code word (string of '0'/'1') from 7 data bits (string of '0'/'1').
// Same calculation as hammingEncode() in HammingCode.cpp.
string encode(const string &data)
{
    int d[7];
    for (int i = 0; i < 7; i++)
        d[i] = data[i] - '0';                     // character '0'/'1' -> number 0/1

    // Each parity bit covers the positions that have its bit set in the position number.
    int p1 = parity(d[0], d[1], d[3], d[4]) ^ d[6];   // positions 1,3,5,7,9,11
    int p2 = parity(d[0], d[2], d[3], d[5]) ^ d[6];   // positions 2,3,6,7,10,11
    int p4 = parity(d[1], d[2], d[3], 0);             // positions 4,5,6,7
    int p8 = parity(d[4], d[5], d[6], 0);             // positions 8,9,10,11

    // Positions: 1=p1 2=p2 3=d0 4=p4 5=d1 6=d2 7=d3 8=p8 9=d4 10=d5 11=d6
    int all[11] = { p1, p2, d[0], p4, d[1], d[2], d[3], p8, d[4], d[5], d[6] };
    string code = "";
    for (int i = 0; i < 11; i++)
        code += (char)('0' + all[i]);
    return code;
}

// Turns a number 0..127 into exactly 7 binary characters, e.g. 65 -> "1000001".
string toBits7(int value)
{
    string bits = "";
    for (int i = 6; i >= 0; i--)
        bits += ((value >> i) & 1) ? '1' : '0';
    return bits;
}

int main(int argc, char *argv[])
{
    // Receiver address: optional first argument, default 127.0.0.1 = this same PC (loopback).
    string host = "127.0.0.1";
    if (argc > 1)
        host = argv[1];

    cout << "===== HAMMING SENDER (peer to peer) =====" << endl;

    // Step 1: read the text to send.
    cout << "Enter text to send (ASCII): ";
    string text;
    getline(cin, text);
    if (text.length() == 0)
    {
        cout << "Nothing to send." << endl;
        return 0;
    }

    // Step 2: build one code word per character.
    int count = (int)text.length();
    string *codes = new string[count];
    for (int i = 0; i < count; i++)
    {
        int ascii = text[i] & 0x7F;               // keep only the low 7 bits
        string bits = toBits7(ascii);
        codes[i] = encode(bits);
        cout << "Character '" << text[i] << "'  ASCII " << ascii
             << "  7-bit " << bits << "  Hamming code " << codes[i] << endl;
    }

    // Step 3: optionally flip ONE bit to simulate a channel error.
    string answer;
    cout << "Which character number to corrupt (1-" << count << ", 0 = none): ";
    getline(cin, answer);
    int which = atoi(answer.c_str());
    if (which >= 1 && which <= count)
    {
        cout << "Which bit position to flip (1-11): ";
        getline(cin, answer);
        int pos = atoi(answer.c_str());
        if (pos >= 1 && pos <= 11)
        {
            // Flip the bit (positions count from 1, the string index from 0).
            char &bit = codes[which - 1][pos - 1];
            bit = (bit == '0') ? '1' : '0';
            cout << "Bit " << pos << " of character " << which
                 << " flipped on purpose -> " << codes[which - 1] << endl;
        }
    }

    // Step 4: start Winsock (must be the first socket call in every Windows program).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Error: WSAStartup failed." << endl;
        return 1;
    }

    // Step 5: create a TCP socket (AF_INET = IPv4, SOCK_STREAM = TCP).
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        cout << "Error: cannot create socket." << endl;
        WSACleanup();
        return 1;
    }

    // Step 6: fill in the address of the receiver (IP + port) and connect.
    // connect() starts the TCP 3-way handshake: SYN, SYN-ACK, ACK.
    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);                    // htons = host to network byte order
    server.sin_addr.s_addr = inet_addr(host.c_str()); // "127.0.0.1" -> 32-bit address
    for (int i = 0; i < 8; i++) server.sin_zero[i] = 0;

    if (connect(sock, (sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        cout << "Cannot connect. Start Hamming_Receiver first." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // Step 7: send each code word as one text line ("\r\n" = CR LF ends the line).
    for (int i = 0; i < count; i++)
    {
        string line = codes[i] + "\r\n";
        send(sock, line.c_str(), (int)line.length(), 0);
        cout << "Sent code word " << (i + 1) << ": " << codes[i] << endl;
    }

    // Step 8: close the connection (TCP FIN) and clean up.
    closesocket(sock);
    WSACleanup();
    delete[] codes;
    cout << "All code words sent. Connection closed." << endl;
    return 0;
}
