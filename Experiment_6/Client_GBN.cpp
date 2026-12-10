// Experiment 6: Go-Back-N Sliding Window Protocol
//
// Problem Statement:
// Write a program to simulate the Go-Back-N mode of the Sliding Window Protocol in peer-to-peer mode and
// demonstrate the captured packet traces using Wireshark.
// File: Client_GBN.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal, which is PowerShell, opened inside this folder):
//   g++ Client_GBN.cpp -o Client_GBN.exe -lws2_32
//   .\Client_GBN.exe                    <- server on this same PC (127.0.0.1)
//   .\Client_GBN.exe 192.168.1.5        <- server on another PC (give its IPv4 address)
// Start Server_GBN.exe FIRST (TCP port 5006). Then enter m (e.g. 2) and the total frames (e.g. 6).
//
// BEGINNER NOTES:
// This is the Go-Back-N SENDER. It sends a window of frames at once and slides the window as ACKs arrive.
// On timeout (select() gives no data for 2 seconds) it goes back to the oldest unacknowledged frame and
// resends everything from there.
// Messages are text lines ending with a newline (\n):  GBN:CONFIG:<m>:<total>  GBN:FRAME:<frameNo>:<seqNo>
// and the server answers  GBN:ACK:<nextExpectedSeq>:<lastAckedFrame>.   END means "all done".
// This is the TCP client: socket() -> connect() -> send()/recv() -> closesocket().

#include <winsock2.h>   // Winsock: socket(), connect(), send(), recv(), select(), closesocket()
#include <windows.h>    // Sleep()
#include <iostream>     // cin / cout
#include <string>       // string
#include <vector>       // vector
#include <cstdlib>      // atoi()
using namespace std;

const int PORT = 5006;      // Server TCP port (must match the server's 5006).
const int TIMEOUT = 2000;   // How long to wait for an ACK before going back (milliseconds).

// Waits at most timeoutMs for ONE complete text line. select() is the timer.
// Returns 1 = got a line, 0 = TIMEOUT, -1 = connection closed or error.
int readLine(SOCKET s, string &pending, string &line, int timeoutMs) {
    while (true) {
        size_t pos = pending.find('\n');            // complete line already buffered?
        if (pos != string::npos) {
            line = pending.substr(0, pos);
            pending.erase(0, pos + 1);
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
            return 1;
        }
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(s, &readSet);
        timeval tv;
        tv.tv_sec = timeoutMs / 1000;
        tv.tv_usec = (timeoutMs % 1000) * 1000;
        int r = select(0, &readSet, NULL, NULL, &tv);   // BLOCKS until data arrives or time is up
        if (r == 0) return 0;                       // nothing arrived: TIMEOUT
        if (r < 0) return -1;
        char buf[512];
        int n = recv(s, buf, sizeof(buf), 0);
        if (n <= 0) return -1;
        pending.append(buf, n);
    }
}

// Sends one text line (adds the \n) with a single send() call.
void sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    send(s, msg.c_str(), (int)msg.size(), 0);
}

// Splits a text at every ':' into pieces, e.g. "GBN:ACK:2:2" -> GBN, ACK, 2, 2.
vector<string> splitColon(const string &text) {
    vector<string> parts;
    string current;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == ':') { parts.push_back(current); current = ""; }
        else current += text[i];
    }
    parts.push_back(current);
    return parts;
}

string num(int v) { return to_string((long long)v); }   // number -> text

int main(int argc, char *argv[]) {
    cout << unitbuf;                                // print every message at once

    // Server address: first command-line argument, default 127.0.0.1 = this same PC (loopback).
    string serverIp = "127.0.0.1";
    if (argc > 1) serverIp = argv[1];

    cout << "=================================================" << endl;
    cout << "          GO-BACK-N (GBN) ARQ CLIENT" << endl;
    cout << "=================================================" << endl;

    cout << "Enter number of sequence bits (m): ";
    int m;
    if (!(cin >> m)) { cout << "\n[ERROR] Please type a number." << endl; return 1; }

    // m = 0 gives window size 0 so nothing could ever be sent: explain and quit.
    if (m <= 0) {
        cout << "\n-------------------------------------------------" << endl;
        cout << "Sequence Bits (m)      : " << m << endl;
        cout << "Sender Window Size (N) : 0 [Formula: 2^m - 1]" << endl;
        cout << "-------------------------------------------------" << endl;
        cout << "\n[ERROR] Window size is 0 (or non-positive)." << endl;
        cout << "In Go-Back-N ARQ, Sender Window Size N = 2^m - 1." << endl;
        cout << "When m = 0, Window Size = 2^0 - 1 = 0." << endl;
        cout << "With a window size of 0, no frames can be loaded into the sender window or transmitted." << endl;
        cout << "Transmission aborted." << endl;
        return 1;
    }
    if (m > 20) { cout << "\n[ERROR] m is too large (use 1 to 20). Transmission aborted." << endl; return 1; }

    int seqSpace = 1 << m;                          // number of different sequence numbers = 2^m
    int windowSize = seqSpace - 1;                  // GBN window size N = 2^m - 1: frames allowed outstanding

    cout << "\n-------------------------------------------------" << endl;
    cout << "Sequence Bits (m)      : " << m << endl;
    cout << "Sequence Number Space  : 0 to " << (seqSpace - 1) << " (Total " << seqSpace << ")" << endl;
    cout << "Sender Window Size (N) : " << windowSize << " [Formula: 2^m - 1]" << endl;
    cout << "-------------------------------------------------" << endl;

    cout << "\nEnter total number of frames to transmit: ";
    int totalFrames;
    if (!(cin >> totalFrames)) { cout << "\n[ERROR] Please type a number." << endl; return 1; }
    if (totalFrames <= 0) {
        cout << "\n[ERROR] Total number of frames must be greater than 0. Transmission aborted." << endl;
        return 1;
    }

    WSADATA wsa;                                    // WSAStartup must come before any socket call
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Client Error: WSAStartup failed" << endl;
        return 1;
    }

    cout << "\nConnecting to server at " << serverIp << ":" << PORT << "..." << endl;

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);    // create the TCP socket
    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr(serverIp.c_str());       // "127.0.0.1" -> 4-byte address
    if (server.sin_addr.s_addr == INADDR_NONE) {
        cout << "Client Error: '" << serverIp << "' is not a valid IPv4 address." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // connect(): open the TCP connection (3-way handshake: SYN, SYN-ACK, ACK).
    if (connect(sock, (sockaddr *)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "\nCould not connect to server." << endl;
        cout << "Make sure Server_GBN.exe is running first on port " << PORT << "." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    cout << "Connected to server successfully!\n" << endl;

    // Tell the server the settings (m and number of frames) before sending data.
    sendLine(sock, "GBN:CONFIG:" + num(m) + ":" + num(totalFrames));

    string pending;                                 // received bytes not yet used
    int base = 1;                                   // oldest frame not yet acknowledged (left edge of the window)
    int nextSeqNum = 1;                             // next frame number to send (right edge of the used window)
    bool failed = false;

    // Keep going until every frame has been acknowledged.
    while (base <= totalFrames) {

        // Send frames back-to-back as long as the window has room (no waiting for ACKs).
        while (nextSeqNum < base + windowSize && nextSeqNum <= totalFrames) {
            int seqNo = (nextSeqNum - 1) % seqSpace;        // sequence number = (frame number - 1) mod 2^m
            string frameMsg = "GBN:FRAME:" + num(nextSeqNum) + ":" + num(seqNo);

            cout << "[SENDER] Sending Frame " << nextSeqNum << " (Seq No: " << seqNo << ")" << endl;
            sendLine(sock, frameMsg);               // SEND the frame
            nextSeqNum++;                           // move the right edge of the window
            Sleep(200);                             // small gap between frames so the output is readable
        }

        // Show the current window.
        int currentWindowEnd = (base + windowSize - 1 < totalFrames) ? base + windowSize - 1 : totalFrames;
        cout << ">>> Current Window: [" << base << " to " << currentWindowEnd << "] | Base: " << base
             << " | Next to Send: " << nextSeqNum << endl;
        cout << ">>> Waiting for ACK for Base Frame " << base << "..." << endl;

        // Wait for an ACK, at most TIMEOUT ms.
        string response;
        int r = readLine(sock, pending, response, TIMEOUT);

        if (r < 0) {                                // server closed the connection
            cout << "\nConnection closed by the server." << endl;
            failed = true;
            break;
        }

        if (r == 0) {
            // TIMEOUT: no ACK came. Go-Back-N resends from the base frame.
            cout << "\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << endl;
            cout << "               TIMER TIMEOUT!" << endl;
            cout << "ACK for Base Frame " << base << " not received within " << TIMEOUT << " ms." << endl;
            cout << "Retransmitting ALL frames in window starting from Frame " << base << " to " << (nextSeqNum - 1)
                 << " (Go-Back-N)..." << endl;
            cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n" << endl;
            nextSeqNum = base;                      // go back: restart sending from the oldest unacknowledged frame
            continue;
        }

        // An ACK arrived: GBN:ACK:<nextExpectedSeq>:<lastAckedFrame>.
        if (response.compare(0, 8, "GBN:ACK:") == 0) {
            vector<string> parts = splitColon(response);
            if (parts.size() < 4) continue;
            int nextExpectedSeq = atoi(parts[2].c_str());
            int lastAckedFrame = atoi(parts[3].c_str());

            cout << "\n[ACK RECEIVED] " << response << endl;
            cout << "--> Cumulative ACK up to Frame " << lastAckedFrame << " (Next Expected Seq: " << nextExpectedSeq << ")" << endl;

            // A cumulative ACK acknowledges ALL frames up to lastAckedFrame: slide the window past them.
            if (lastAckedFrame >= base) {
                int oldBase = base;
                base = lastAckedFrame + 1;
                cout << ">>> Window SLID from Base " << oldBase << " -> " << base << "\n" << endl;
            }
        }
    }

    if (!failed) {
        sendLine(sock, "END");                      // all frames acknowledged: tell the server we are done
        cout << "\n=================================================" << endl;
        cout << "All " << totalFrames << " frames transmitted and acknowledged successfully." << endl;
        cout << "=================================================" << endl;
    }

    closesocket(sock);                              // close the TCP connection (FIN packets are sent)
    WSACleanup();
    return failed ? 1 : 0;
}
