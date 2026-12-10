// Experiment 6: Go-Back-N Sliding Window Protocol
//
// Problem Statement:
// Write a program to simulate the Go-Back-N mode of the Sliding Window Protocol in peer-to-peer mode and
// demonstrate the captured packet traces using Wireshark.
// File: Server_GBN.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal, which is PowerShell, opened inside this folder):
//   g++ Server_GBN.cpp -o Server_GBN.exe -lws2_32
//   .\Server_GBN.exe            <- start the SERVER FIRST, it waits for the client on TCP port 5006
// Then in a second terminal (see Client_GBN.cpp):  .\Client_GBN.exe   and enter m = 2 and 6 frames.
//
// BEGINNER NOTES:
// Go-Back-N (GBN): the sender may send up to N = 2^m - 1 frames in a row WITHOUT waiting for each ACK
// (m = number of sequence-number bits). The receiver only accepts frames IN ORDER and sends cumulative ACKs.
// If a frame or ACK is lost the sender times out and goes BACK to the oldest unacknowledged frame (base),
// re-sending that frame and every frame after it.
// Message formats over TCP (each message is ONE text line ending with a newline character \n):
//   GBN:CONFIG:<m>:<totalFrames>   GBN:FRAME:<frameNo>:<seqNo>   GBN:ACK:<nextExpectedSeq>:<lastAckedFrame>
// This is the RECEIVER (TCP server): socket() -> bind() -> listen() -> accept() -> recv()/send() -> closesocket().
// rand() is used to SIMULATE lost frames (25 percent) and lost ACKs (15 percent), so every run is different.

#include <winsock2.h>   // Winsock: socket(), bind(), listen(), accept(), recv(), send(), closesocket()
#include <windows.h>    // Sleep(), GetTickCount()
#include <iostream>     // cout
#include <string>       // string
#include <vector>       // vector
#include <cstdlib>      // rand(), srand(), atoi()
using namespace std;

const int PORT = 5006;  // TCP port the server listens on (the client uses the same port).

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

// Splits a text at every ':' into pieces, e.g. "GBN:FRAME:3:2" -> GBN, FRAME, 3, 2.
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
    cout << "          GO-BACK-N (GBN) ARQ SERVER" << endl;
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
    int expectedFrame = 1;                          // next frame number the receiver will accept (receiver window = 1)
    int lastAckedFrame = 0;                         // last frame accepted in order

    // Main loop: read one message at a time.
    while (true) {
        string message;
        int r = readLine(client, pending, message);

        // END message or closed connection means the transmission is complete.
        if (r < 0 || message == "END") {
            cout << "\n=================================================" << endl;
            cout << "Transmission completed. All frames received!" << endl;
            cout << "=================================================" << endl;
            break;
        }

        // First message: the client tells us m and the total number of frames.
        if (message.compare(0, 11, "GBN:CONFIG:") == 0) {
            vector<string> parts = splitColon(message);
            if (parts.size() < 4) { cout << "Invalid format: " << message << endl; continue; }
            m = atoi(parts[2].c_str());
            totalFrames = atoi(parts[3].c_str());

            if (m <= 0) { seqSpace = 1; windowSize = 0; }
            else {
                seqSpace = 1 << m;                  // sequence numbers range over 0 .. 2^m - 1
                windowSize = seqSpace - 1;          // GBN sender window size N = 2^m - 1
            }

            cout << "----------------- CONFIGURATION -----------------" << endl;
            cout << "Sequence Bits (m)     : " << m << endl;
            cout << "Sequence Number Space : " << (seqSpace <= 1 ? string("0") : "0 to " + num(seqSpace - 1)) << endl;
            cout << "Sender Window Size (N): " << windowSize << " [Formula: 2^m - 1]" << endl;
            cout << "Receiver Window Size  : 1" << endl;
            cout << "Total Expected Frames : " << totalFrames << endl;
            cout << "-------------------------------------------------\n" << endl;

            if (windowSize <= 0) {                  // a window of 0 means nothing can be sent
                cout << "[ERROR] Sender Window Size is 0 (m = " << m << ")! No frames can be transmitted." << endl;
                cout << "Closing session for this connection.\n" << endl;
                break;
            }
            continue;
        }

        // A data frame: GBN:FRAME:<frameNumber>:<sequenceNumber>.
        if (message.compare(0, 10, "GBN:FRAME:") == 0) {
            vector<string> parts = splitColon(message);
            if (parts.size() != 4) { cout << "Invalid format: " << message << endl; continue; }

            int frameNumber = atoi(parts[2].c_str());       // which frame this is (1, 2, 3 ...)
            int seqNo = atoi(parts[3].c_str());             // its sequence number = (frame number - 1) mod 2^m
            int expectedSeq = (expectedFrame - 1) % seqSpace;   // the sequence number the receiver is waiting for

            cout << "-------------------------------------------------" << endl;
            cout << "Received: Frame " << frameNumber << " (Seq No: " << seqNo << ")" << endl;
            cout << "Expected: Frame " << expectedFrame << " (Seq No: " << expectedSeq << ")" << endl;

            Sleep(300);                             // pretend processing takes a little time

            // Simulate packet loss: roll 0-99, below 25 = 25 percent chance the frame is 'lost'.
            int chance = rand() % 100;
            if (chance < 25) {                      // frame lost: send NO ACK, so the client times out and goes back
                cout << "!!! [SIMULATION] Frame " << frameNumber << " LOST / CORRUPTED in transit !!!" << endl;
                cout << "No ACK sent. Sender will timeout." << endl;
                continue;
            }

            if (frameNumber == expectedFrame && seqNo == expectedSeq) {
                // In-order frame: accept it.
                cout << "-> Frame " << frameNumber << " ACCEPTED!" << endl;
                lastAckedFrame = expectedFrame;     // this frame is now acknowledged
                expectedFrame++;                    // now wait for the next frame
                int nextExpectedSeq = (expectedFrame - 1) % seqSpace;

                // Simulate ACK loss: another roll, 15 percent chance the ACK itself is lost.
                int ackChance = rand() % 100;
                if (ackChance < 15) {
                    cout << "!!! [SIMULATION] ACK for Frame " << frameNumber << " LOST in transit !!!" << endl;
                    continue;
                }

                // Cumulative ACK: tells the sender everything up to lastAckedFrame arrived.
                string ackMsg = "GBN:ACK:" + num(nextExpectedSeq) + ":" + num(lastAckedFrame);
                cout << "Sending: Cumulative ACK for Frame " << lastAckedFrame << " (NextExpected Seq: " << nextExpectedSeq << ")" << endl;
                sendLine(client, ackMsg);
            } else {
                // Out-of-order frame (an earlier one was lost): the GBN receiver discards it.
                cout << "-> Out-of-order Frame! Expected Frame " << expectedFrame << ", received Frame " << frameNumber << endl;
                cout << "-> Discarding Frame " << frameNumber << "." << endl;

                // Re-send the ACK for the last good frame so the sender knows where we are.
                if (lastAckedFrame > 0) {
                    int nextExpectedSeq = (expectedFrame - 1) % seqSpace;
                    string ackMsg = "GBN:ACK:" + num(nextExpectedSeq) + ":" + num(lastAckedFrame);
                    cout << "Re-sending ACK for last valid Frame " << lastAckedFrame << " (Seq: " << nextExpectedSeq << ")" << endl;
                    sendLine(client, ackMsg);
                }
            }
        }
    }

    // Close both sockets and shut Winsock down: the port is free again at once.
    closesocket(client);
    closesocket(listenSock);
    WSACleanup();
    return 0;
}
