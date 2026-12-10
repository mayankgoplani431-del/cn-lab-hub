// Experiment 3: Error Detection and Correction Using Hamming Code
//
// Problem Statement:
// Write a program for error detection and correction for 7/8-bit ASCII codes using Hamming code.
// Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode.
// File: Hamming_Receiver.cpp   (run this FIRST, then Hamming_Sender)
//
// HOW TO COMPILE / RUN (VS Code terminal, PowerShell, inside the Experiment_3 folder):
//     g++ Hamming_Receiver.cpp -o Hamming_Receiver.exe -lws2_32
//     .\Hamming_Receiver.exe
//
// BEGINNER NOTES:
// This is the RECEIVER (peer 2, the TCP "server"). It listens on port 6003, accepts one
// connection and reads one 11-bit Hamming code word per line (each line ends with CR LF).
// For each code word it:
//   1. recomputes the 4 parity checks (the "syndrome"),
//   2. reads the syndrome as a binary number = POSITION of the wrong bit (0 = no error),
//   3. flips that bit to correct it,
//   4. removes the parity bits (positions 1,2,4,8) to get the 7 data bits = the ASCII code,
//   5. prints the recovered character.
// Hamming code can correct only ONE wrong bit per code word.
//
// SOCKET CALLS USED (Berkeley sockets, Windows version = Winsock):
//   WSAStartup() -> socket() -> bind() -> listen() -> accept() -> recv() -> closesocket() -> WSACleanup()

#include <winsock2.h>   // Winsock: socket(), bind(), listen(), accept(), recv() ...
#include <iostream>     // cout
#include <string>       // string type
using namespace std;

const int PORT = 6003;  // port to listen on (the sender uses the same one)

// Returns the error position (0 = no error) for an 11-character code word of '0'/'1'.
// Same logic as findErrorPosition() in HammingCode.cpp.
int findErrorPosition(const string &code)
{
    int error = 0;
    int n = (int)code.length();
    // Check each parity position 1, 2, 4, 8.
    for (int p = 1; p <= n; p *= 2)
    {
        int value = 0;
        // XOR all bits whose position number has the bit 'p' set.
        for (int pos = 1; pos <= n; pos++)
        {
            if ((pos & p) != 0)
                value ^= code[pos - 1] - '0';
        }
        // A failed check adds its weight (1, 2, 4, 8) to the error position.
        error += value * p;
    }
    return error;
}

// True if the text is exactly 11 characters, all '0' or '1'.
bool isCodeWord(const string &s)
{
    if (s.length() != 11) return false;
    for (int i = 0; i < 11; i++)
        if (s[i] != '0' && s[i] != '1') return false;
    return true;
}

// Handles one received line (= one code word). 'message' collects the recovered text.
void processCodeWord(string line, int number, string &message)
{
    cout << endl;
    cout << "--- Code word " << number << " ---" << endl;
    cout << "Received code word : " << line << endl;

    // Only 11-bit binary code words are accepted.
    if (!isCodeWord(line))
    {
        cout << "Invalid code word (need 11 bits of 0/1). Skipped." << endl;
        return;
    }

    int errorPosition = findErrorPosition(line);
    string code = line;

    if (errorPosition == 0)
    {
        cout << "Syndrome           : 0  -> No error detected." << endl;
    }
    else
    {
        cout << "Syndrome           : " << errorPosition
             << "  -> Error detected at bit: " << errorPosition << endl;
        // Flip the wrong bit (positions count from 1, the string index from 0).
        code[errorPosition - 1] = (code[errorPosition - 1] == '0') ? '1' : '0';
        cout << "Error corrected." << endl;
    }
    cout << "Corrected code word: " << code << endl;

    // Remove the parity bits: keep positions that are NOT powers of 2.
    string data = "";
    for (int pos = 1; pos <= 11; pos++)
    {
        if ((pos & (pos - 1)) != 0)
            data += code[pos - 1];
    }
    int ascii = 0;
    for (int i = 0; i < 7; i++)
        ascii = ascii * 2 + (data[i] - '0');      // binary text -> number

    cout << "Data bits          : " << data << "  (ASCII " << ascii << ")" << endl;
    cout << "Recovered character: '" << (char)ascii << "'" << endl;
    message += (char)ascii;
}

int main()
{
    cout << "===== HAMMING RECEIVER (peer to peer) =====" << endl;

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

    // bind(): attach the socket to port 6003 on all network cards of this PC.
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

    string message = "";     // the recovered text
    string pending = "";     // bytes received but not yet a complete line
    int number = 0;
    char buffer[256];

    // recv() returns the number of bytes received, 0 when the sender closed, <0 on error.
    // TCP is a byte stream: one recv() may hold half a line or several lines, so we collect
    // the bytes in 'pending' and cut out a line every time a '\n' (LF) appears.
    int n;
    while ((n = recv(conn, buffer, sizeof(buffer), 0)) > 0)
    {
        pending.append(buffer, n);
        size_t nl;
        while ((nl = pending.find('\n')) != string::npos)
        {
            string line = pending.substr(0, nl);
            pending.erase(0, nl + 1);
            // remove the CR and spaces at the end/start (trim)
            while (!line.empty() && (line[line.length() - 1] == '\r' || line[line.length() - 1] == ' '))
                line.erase(line.length() - 1);
            while (!line.empty() && line[0] == ' ')
                line.erase(0, 1);
            number++;
            processCodeWord(line, number, message);
        }
    }

    cout << endl;
    cout << "Sender closed the connection." << endl;
    cout << "Recovered message  : " << message << endl;

    closesocket(conn);
    closesocket(listener);
    WSACleanup();
    return 0;
}
