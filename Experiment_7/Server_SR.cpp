// Experiment 7: Selective Repeat Sliding Window Protocol
//
// Problem Statement:
// Write a program to simulate the Selective Repeat mode of the Sliding Window Protocol in peer-to-peer mode
// and demonstrate the captured packet traces using Wireshark.
// File: Server_SR.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal, which is PowerShell, opened inside this folder):
//   g++ Server_SR.cpp -o Server_SR.exe -lws2_32
//   .\Server_SR.exe             <- start the SERVER FIRST, it waits for the client on TCP port 5007
// Then in a second terminal (see Client_SR.cpp):  .\Client_SR.exe   and enter m = 3 and 8 frames.
//
// BEGINNER NOTES:
// Selective Repeat (SR): like Go-Back-N the sender sends a WINDOW of frames (W = 2^(m-1), m = sequence bits),
// but each frame is acknowledged INDIVIDUALLY and the receiver BUFFERS out-of-order frames.
// On a timeout only the ONE missing frame is re-sent (not everything after it).
// Message formats over TCP (each message is ONE text line ending with a newline character \n):
//   SR:CONFIG:<m>:<totalFrames>   SR:FRAME:<frameNo>:<seqNo>   SR:ACK:<seqNo>:<frameNo>
// This is the RECEIVER (TCP server): socket() -> bind() -> listen() -> accept() -> recv()/send() -> closesocket().
// rand() is used to SIMULATE lost frames (25 percent) and lost ACKs (15 percent), so every run is different.

#include <winsock2.h>   // Winsock: socket(), bind(), listen(), accept(), recv(), send(), closesocket()
#include <windows.h>    // Sleep(), GetTickCount()
#include <iostream>     // cout
#include <string>       // string
#include <vector>       // vector
#include <cstdlib>      // rand(), srand(), atoi()
using namespace std;

const int PORT = 5007;  // TCP port the server listens on (the client uses the same port).

// Reads bytes from the socket until a full text line (ending with \n) is available.
// Returns 1 = got a line (without the \n), -1 = connection closed or error.
int readLine(SOCKET s, string &pending, string &line) {
    while (true) {
        size_t pos = pending.find('\n');            // complete line already buffered?
        if (pos != string::npos) {
            line = pending.substr(0, pos);
            pending.erase(0, pos + 1);
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
            return 1;
        }
        char buf[512];
        int n = recv(s, buf, sizeof(buf), 0);       // BLOCKS until bytes arrive
        if (n <= 0) return -1;                      // 0 = client closed, <0 = error
        pending.append(buf, n);
    }
}

// Sends one text line (adds the \n) with a single send() call.
void sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    send(s, msg.c_str(), (int)msg.size(), 0);
}

// Splits a text at every ':' into pieces, e.g. "SR:FRAME:3:2" -> SR, FRAME, 3, 2.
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

int main() {
    cout << unitbuf;                                // print every message at once
    srand((unsigned)(GetTickCount() ^ GetCurrentProcessId()));   // seed the random generator

    WSADATA wsa;                                    // WSAStartup must come before any socket call
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Server Error: WSAStartup failed" << endl;
        return 1;
    }

    // socket(): create the TCP socket (AF_INET = IPv4, SOCK_STREAM = TCP).
    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    BOOL yes = TRUE;                                // SO_REUSEADDR: the port can be reused at once after exit
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));

    // bind(): attach the socket to the port on all network cards of this PC.
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);                    // htons = host to network byte order
    if (bind(listenSock, (sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Server Error: bind failed on port " << PORT << " (is another server already running?)" << endl;
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }
    listen(listenSock, 1);                          // listen(): start waiting for clients

    cout << "=================================================" << endl;
    cout << "      SELECTIVE REPEAT (SR) ARQ SERVER" << endl;
    cout << "=================================================" << endl;
    cout << "Server started... Listening on port: " << PORT << endl;
    cout << "Waiting for client connection...\n" << endl;

    // accept(): BLOCKS until the client connects (TCP 3-way handshake). Returns the socket for that client.
    sockaddr_in clientAddr;
    int clientLen = sizeof(clientAddr);
    SOCKET client = accept(listenSock, (sockaddr *)&clientAddr, &clientLen);
    if (client == INVALID_SOCKET) {
        cout << "Server Error: accept failed" << endl;
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }
    cout << "Client connected: /" << inet_ntoa(clientAddr.sin_addr) << "\n" << endl;

    string pending;                                 // received bytes not yet used
    int m = 0, totalFrames = 0, seqSpace = 0, windowSize = 0;   // filled in by the CONFIG message
    int rcvBase = 1;                                // left edge of the receiver window = next frame to deliver in order
    vector<bool> receivedBuffer;                    // receivedBuffer[n] = true when frame n has arrived (even out of order)

    // Main loop: read one message at a time.
    while (true) {
        string message;
        int r = readLine(client, pending, message);

        // END message or closed connection: transmission finished.
        if (r < 0 || message == "END") {
            cout << "\n=================================================" << endl;
            cout << "Transmission completed. All frames delivered to application layer!" << endl;
            cout << "=================================================" << endl;
            break;
        }

        // First message: the client sends m and the total frame count.
        if (message.compare(0, 10, "SR:CONFIG:") == 0) {
            vector<string> parts = splitColon(message);
            if (parts.size() < 4) { cout << "Invalid format: " << message << endl; continue; }
            m = atoi(parts[2].c_str());
            totalFrames = atoi(parts[3].c_str());

            if (m <= 0) { seqSpace = 1; windowSize = 0; }
            else {
                seqSpace = 1 << m;                  // sequence numbers run 0 .. 2^m - 1
                windowSize = 1 << (m - 1);          // SR window size is 2^(m-1) for sender and receiver
            }

            cout << "----------------- CONFIGURATION -----------------" << endl;
            cout << "Sequence Bits (m)       : " << m << endl;
            cout << "Sequence Number Space   : " << (seqSpace <= 1 ? string("0") : "0 to " + num(seqSpace - 1) + " (Total " + num(seqSpace) + ")") << endl;
            cout << "Sender Window Size (W)  : " << windowSize << " [Formula: 2^(m-1)]" << endl;
            cout << "Receiver Window Size (W): " << windowSize << " [Formula: 2^(m-1)]" << endl;
            cout << "Total Expected Frames   : " << totalFrames << endl;
            cout << "-------------------------------------------------\n" << endl;

            if (windowSize <= 0 || totalFrames <= 0) {      // invalid settings: nothing can be sent
                cout << "[ERROR] Window Size is 0 (m = " << m << ") or total frames is invalid! No frames can be transmitted." << endl;
                cout << "Closing session for this connection.\n" << endl;
                break;
            }

            receivedBuffer.assign(totalFrames + 1, false);  // the 'frame received' table (index 1..totalFrames)
            continue;
        }

        // A data frame: SR:FRAME:<frameNumber>:<sequenceNumber>.
        if (message.compare(0, 9, "SR:FRAME:") == 0) {
            vector<string> parts = splitColon(message);
            if (parts.size() != 4 || receivedBuffer.empty()) { cout << "Invalid format: " << message << endl; continue; }

            int frameNumber = atoi(parts[2].c_str());       // which frame this is (1, 2, 3 ...)
            int seqNo = atoi(parts[3].c_str());             // its sequence number = (frame number - 1) mod 2^m

            cout << "-------------------------------------------------" << endl;
            cout << "Received: Frame " << frameNumber << " (Seq No: " << seqNo << ")" << endl;
            int rcvEnd = (rcvBase + windowSize - 1 < totalFrames) ? rcvBase + windowSize - 1 : totalFrames;  // right edge of window
            cout << "Current Receiver Window: [" << rcvBase << " to " << rcvEnd << "]" << endl;

            Sleep(250);                             // pretend processing takes a little time

            // Simulate frame loss: roll 0-99, below 25 = 25 percent chance this frame is 'lost'.
            int chance = rand() % 100;
            if (chance < 25) {                      // frame lost: no ACK, the client times out for this frame only
                cout << "!!! [SIMULATION] Frame " << frameNumber << " LOST in transit !!!" << endl;
                cout << "No ACK sent. Sender will timeout for this specific frame." << endl;
                continue;
            }

            if (frameNumber >= rcvBase && frameNumber <= rcvEnd) {
                // Case 1: the frame lies inside the receiver window: accept and buffer it (even if out of order).
                receivedBuffer[frameNumber] = true;
                cout << "-> Frame " << frameNumber << " accepted and buffered in receive window." << endl;

                // Simulate ACK loss: 15 percent chance the ACK is lost.
                int ackChance = rand() % 100;
                if (ackChance < 15) {
                    cout << "!!! [SIMULATION] Individual ACK for Frame " << frameNumber << "LOST in transit !!!" << endl;
                } else {
                    // Build an INDIVIDUAL ACK for exactly this frame.
                    string ackMsg = "SR:ACK:" + num(seqNo) + ":" + num(frameNumber);
                    cout << "Sending: Individual ACK for Frame " << frameNumber << " (Seq: " << seqNo << ")" << endl;
                    sendLine(client, ackMsg);
                }

                // The frame at the left edge arrived: deliver it and all following buffered frames, then slide the window.
                if (frameNumber == rcvBase) {
                    int oldBase = rcvBase;
                    while (rcvBase <= totalFrames && receivedBuffer[rcvBase]) {
                        cout << "   [DELIVERED] Frame " << rcvBase << " delivered to Application Layer." << endl;
                        rcvBase++;
                    }
                    int newEnd = (rcvBase + windowSize - 1 < totalFrames) ? rcvBase + windowSize - 1 : totalFrames;
                    cout << ">>> Receiver Window SLID: [" << oldBase << " to " << rcvEnd << "] -> [" << rcvBase << " to " << newEnd << "]" << endl;
                }
            }
            else if (frameNumber < rcvBase && frameNumber >= 1) {
                // Case 2: already delivered earlier, so it is a duplicate (our ACK was probably lost).
                cout << "-> Duplicate Frame " << frameNumber << " (already delivered)." << endl;
                cout << "Re-sending individual ACK for Frame " << frameNumber << " (Seq: " << seqNo << ")" << endl;
                sendLine(client, "SR:ACK:" + num(seqNo) + ":" + num(frameNumber));
            }
            else {
                // Case 3: outside the receiver window, so it is ignored.
                cout << "-> Frame " << frameNumber << " outside receiver window! Discarded." << endl;
            }
        }
    }

    // Close both sockets and shut Winsock down: the port is free again at once.
    closesocket(client);
    closesocket(listenSock);
    WSACleanup();
    return 0;
}
