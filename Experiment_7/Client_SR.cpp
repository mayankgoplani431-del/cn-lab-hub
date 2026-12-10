// Experiment 7: Selective Repeat Sliding Window Protocol
//
// Problem Statement:
// Write a program to simulate the Selective Repeat mode of the Sliding Window Protocol in peer-to-peer mode
// and demonstrate the captured packet traces using Wireshark.
// File: Client_SR.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal, which is PowerShell, opened inside this folder):
//   g++ Client_SR.cpp -o Client_SR.exe -lws2_32
//   .\Client_SR.exe                     <- server on this same PC (127.0.0.1)
//   .\Client_SR.exe 192.168.1.5         <- server on another PC (give its IPv4 address)
// Start Server_SR.exe FIRST (TCP port 5007). Then enter m (e.g. 3) and the total frames (e.g. 8).
//
// BEGINNER NOTES:
// This is the Selective Repeat SENDER: it sends a window of frames, keeps a separate timer for every frame,
// and re-sends only the frame whose timer expired. ACKs are individual (one per frame).
// Every 100 ms the loop checks (with select()) whether an ACK has arrived, and then checks all frame timers.
// Messages are text lines ending with a newline (\n):  SR:CONFIG:<m>:<total>  SR:FRAME:<frameNo>:<seqNo>
// and the server answers  SR:ACK:<seqNo>:<frameNo>.   END means "all done".
// This is the TCP client: socket() -> connect() -> send()/recv() -> closesocket().

#include <winsock2.h>   // Winsock: socket(), connect(), send(), recv(), select(), closesocket()
#include <windows.h>    // Sleep(), GetTickCount()
#include <iostream>     // cin / cout
#include <string>       // string
#include <vector>       // vector
#include <cstdlib>      // atoi()
using namespace std;

const int PORT = 5007;      // Server TCP port (must match the server's 5007).
const int TIMEOUT = 2000;   // Retransmission timeout per frame (milliseconds).

// Waits at most timeoutMs for ONE complete text line. select() is the timer.
// Returns 1 = got a line, 0 = nothing arrived in time, -1 = connection closed or error.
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
        if (r == 0) return 0;                       // nothing arrived: no ACK in this short wait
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

// Splits a text at every ':' into pieces, e.g. "SR:ACK:2:3" -> SR, ACK, 2, 3.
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
    cout << "      SELECTIVE REPEAT (SR) ARQ CLIENT" << endl;
    cout << "=================================================" << endl;

    cout << "Enter number of sequence bits (m): ";
    int m;
    if (!(cin >> m)) { cout << "\n[ERROR] Please type a number." << endl; return 1; }

    // m must be at least 1 for Selective Repeat (window 2^(m-1) would be 0). Explain and quit.
    if (m <= 0) {
        cout << "\n-------------------------------------------------" << endl;
        cout << "Sequence Bits (m)       : " << m << endl;
        cout << "Sender Window Size (W)  : 0 [Formula: 2^(m-1)]" << endl;
        cout << "Receiver Window Size (W): 0 [Formula: 2^(m-1)]" << endl;
        cout << "-------------------------------------------------" << endl;
        cout << "\n[ERROR] Window size is 0 (or non-positive)." << endl;
        cout << "In Selective Repeat ARQ, Window Size W = 2^(m-1)." << endl;
        cout << "When m = 0 (or m < 1), Window Size is 0. No frames can be transmitted with a window size of 0." << endl;
        cout << "Selective Repeat requires m >= 1 (Window Size >= 1). Transmission aborted." << endl;
        return 1;
    }
    if (m > 20) { cout << "\n[ERROR] m is too large (use 1 to 20). Transmission aborted." << endl; return 1; }

    int seqSpace = 1 << m;                          // number of different sequence numbers = 2^m
    int windowSize = 1 << (m - 1);                  // Selective Repeat window size = 2^(m-1)

    cout << "\n-------------------------------------------------" << endl;
    cout << "Sequence Bits (m)      : " << m << endl;
    cout << "Sequence Number Space  : 0 to " << (seqSpace - 1) << " (Total " << seqSpace << ")" << endl;
    cout << "Sender Window Size (W) : " << windowSize << " [Formula: 2^(m-1)]" << endl;
    cout << "Receiver Window Size   : " << windowSize << " [Formula: 2^(m-1)]" << endl;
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
        cout << "Make sure Server_SR.exe is running first on port " << PORT << "." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }
    cout << "Connected to server successfully!\n" << endl;

    // Send the settings (m, number of frames) to the server first.
    sendLine(sock, "SR:CONFIG:" + num(m) + ":" + num(totalFrames));

    // Frame tracking tables, index 1..totalFrames.
    vector<bool> acked(totalFrames + 1, false);     // acked[n]    = true once frame n was acknowledged
    vector<bool> sent(totalFrames + 1, false);      // sent[n]     = true once frame n was sent at least once
    vector<DWORD> sentTime(totalFrames + 1, 0);     // sentTime[n] = time (ms) frame n was last sent: its own timer

    string pending;                                 // received bytes not yet used
    int base = 1;                                   // oldest unacknowledged frame = left edge of the sender window
    bool failed = false;

    // Repeat until all frames are acknowledged.
    while (base <= totalFrames) {

        DWORD now = GetTickCount();                 // current time, used for the timeout checks

        // Step 1: send every frame in the window that has not been sent yet.
        for (int frame = base; frame < base + windowSize && frame <= totalFrames; frame++) {
            if (!sent[frame] && !acked[frame]) {
                int seqNo = (frame - 1) % seqSpace;         // sequence number = (frame number - 1) mod 2^m
                string msg = "SR:FRAME:" + num(frame) + ":" + num(seqNo);

                cout << "[SENDER] Sending Frame " << frame << " (Seq No: " << seqNo << ")" << endl;
                sendLine(sock, msg);                // SEND the frame
                sent[frame] = true;                 // remember it has been sent
                sentTime[frame] = GetTickCount();   // start this frame's own timer
                Sleep(150);                         // small gap so the output is readable
            }
        }

        // Step 2: check each outstanding frame for its OWN timeout.
        for (int frame = base; frame < base + windowSize && frame <= totalFrames; frame++) {
            if (sent[frame] && !acked[frame]) {
                if ((long)(now - sentTime[frame]) >= TIMEOUT) {         // this frame waited too long without an ACK (signed: sentTime may be newer than 'now')
                    int seqNo = (frame - 1) % seqSpace;
                    cout << "\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << endl;
                    cout << "       TIMEOUT for Frame " << frame << " (Seq No: " << seqNo << ")!" << endl;
                    cout << "Selective Retransmission: Retransmitting ONLY Frame " << frame << "..." << endl;
                    cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << endl;

                    sendLine(sock, "SR:FRAME:" + num(frame) + ":" + num(seqNo));   // re-send ONLY this frame
                    sentTime[frame] = GetTickCount();
                    Sleep(150);
                }
            }
        }

        // Step 3: look for an incoming ACK (waits at most 100 ms, so the loop keeps running and the timers are checked).
        string response;
        int r = readLine(sock, pending, response, 100);
        if (r < 0) {                                // server closed the connection
            cout << "\nConnection closed by the server." << endl;
            failed = true;
            break;
        }

        // An individual ACK: SR:ACK:<seqNo>:<frameNumber>.
        if (r == 1 && response.compare(0, 7, "SR:ACK:") == 0) {
            vector<string> parts = splitColon(response);
            if (parts.size() < 4) continue;
            int ackSeq = atoi(parts[2].c_str());
            int ackFrame = atoi(parts[3].c_str());

            // A valid ACK for a frame we had not yet marked as acknowledged.
            if (ackFrame >= 1 && ackFrame <= totalFrames && !acked[ackFrame]) {
                acked[ackFrame] = true;             // mark this one frame as acknowledged
                cout << "\n[ACK RECEIVED] Frame " << ackFrame << " (Seq No: " << ackSeq << ")ACKNOWLEDGED individually." << endl;

                // The oldest frame was acknowledged: slide the window past all consecutive acknowledged frames.
                if (ackFrame == base) {
                    int oldBase = base;
                    while (base <= totalFrames && acked[base]) base++;
                    int winEnd = (base + windowSize - 1 < totalFrames) ? base + windowSize - 1 : totalFrames;
                    cout << ">>> Window SLID: Base " << oldBase << " -> " << base << " | Window: ["
                         << base << " to " << winEnd << "]\n" << endl;
                }
            }
        }
    }

    if (!failed) {
        sendLine(sock, "END");                      // all frames acknowledged: tell the server we are finished
        cout << "\n=================================================" << endl;
        cout << "All " << totalFrames << " frames transmitted and individually acknowledged successfully." << endl;
        cout << "=================================================" << endl;
    }

    closesocket(sock);                              // close the TCP connection
    WSACleanup();
    return failed ? 1 : 0;
}
