// Experiment 5: One-Bit Sliding Window Protocol (Stop-and-Wait ARQ)
//
// Problem Statement:
// Write a program to simulate the One-Bit ARQ mode of the Sliding Window Protocol in peer-to-peer mode and
// demonstrate the captured packet traces using Wireshark.
// File: Client_ARQ.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal, which is PowerShell, opened inside this folder):
//   g++ Client_ARQ.cpp -o Client_ARQ.exe -lws2_32
//   .\Client_ARQ.exe                    <- server on this same PC (127.0.0.1)
//   .\Client_ARQ.exe 192.168.1.5        <- server on another PC (give its IPv4 address)
// Start Server_ARQ.exe FIRST (TCP port 5005), then this client in a second terminal.
// Type text lines; each line is one frame. Type /stop to finish.
//
// BEGINNER NOTES:
// This is the ARQ sender. It sends ONE frame, starts a 2 second timer and waits for the matching ACK.
// If no ACK arrives in time (select() times out) it retransmits the same frame, until it is acknowledged.
// After each acknowledged frame the 1-bit sequence number flips (0 -> 1 -> 0 ...).
// PROTOCOL NOTE: every message is ONE line of plain text ending with a newline character (\n):
//   frame  ARQ:FRAME:<seqBit>:<data>     ack  ARQ:ACK:<seqBit>     end  END
// This is the "client" side of the TCP socket:  socket() -> connect() -> send() / recv() -> closesocket()

#include <winsock2.h>   // Winsock: socket(), connect(), send(), recv(), select(), closesocket()
#include <windows.h>    // Sleep()
#include <iostream>     // cin / cout
#include <string>       // string
using namespace std;

const int PORT = 5005;          // Server port number (must match the server's 5005).
const int TIMEOUT = 2000;       // ARQ timeout = 2 seconds: how long (ms) to wait for an ACK before resending.

// Waits at most timeoutMs for ONE complete text line from the socket.
// select() is the timer: it returns 0 when nothing arrived in time.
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
        fd_set readSet;                             // the set of sockets we are waiting on
        FD_ZERO(&readSet);
        FD_SET(s, &readSet);
        timeval tv;
        tv.tv_sec = timeoutMs / 1000;
        tv.tv_usec = (timeoutMs % 1000) * 1000;
        int r = select(0, &readSet, NULL, NULL, &tv);   // BLOCKS until data arrives or the time is up
        if (r == 0) return 0;                       // nothing arrived: TIMEOUT
        if (r < 0) return -1;
        char buf[512];
        int n = recv(s, buf, sizeof(buf), 0);
        if (n <= 0) return -1;
        pending.append(buf, n);
    }
}

// Sends one text line (adds the \n at the end) with a single send() call.
void sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    send(s, msg.c_str(), (int)msg.size(), 0);
}

int main(int argc, char *argv[]) {
    cout << unitbuf;                                // print every message at once

    // Server address: first command-line argument, default 127.0.0.1 = this same PC (loopback).
    string serverIp = "127.0.0.1";
    if (argc > 1) serverIp = argv[1];

    WSADATA wsa;                                    // WSAStartup must come before any socket call
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Client Error: WSAStartup failed" << endl;
        return 1;
    }

    cout << "=================================" << endl;
    cout << "        1-BIT ARQ CLIENT" << endl;
    cout << "=================================" << endl;
    cout << "Connecting to server..." << endl;

    // socket(): create a TCP socket.
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr(serverIp.c_str());   // text "127.0.0.1" -> 4-byte address
    if (server.sin_addr.s_addr == INADDR_NONE) {
        cout << "Client Error: '" << serverIp << "' is not a valid IPv4 address." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // connect(): open the TCP connection (3-way handshake: SYN, SYN-ACK, ACK).
    if (connect(sock, (sockaddr *)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "\nCould not connect to server." << endl;
        cout << "Make sure Server_ARQ.exe is running first (port " << PORT << ")." << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server: " << serverIp << ":" << PORT << endl;
    cout << "\nEnter any text to send, or type '/stop' to exit." << endl;

    string pending;                                 // received bytes not yet used
    int sequenceBit = 0;                            // sequence bit of the frame being sent. Starts at 0.

    // Outer loop: one iteration per message typed by the user.
    while (true) {
        cout << "\nEnter data: ";
        string data;
        if (!getline(cin, data)) break;             // keyboard closed: finish
        if (!data.empty() && data[data.size() - 1] == '\r') data.erase(data.size() - 1);

        if (data == "/stop" || data == "/STOP") break;   // typing /stop ends the session
        if (data.empty()) {                         // ignore empty input
            cout << "Data cannot be empty." << endl;
            continue;
        }

        bool acknowledged = false;                  // becomes true only when the correct ACK has arrived
        bool connectionLost = false;

        // Inner loop = retransmission loop: repeat sending until the ACK arrives.
        while (!acknowledged) {
            cout << "\n---------------------------------" << endl;
            cout << "Sending data: " << data << endl;
            cout << "Sequence Bit = " << sequenceBit << endl;
            cout << "Starting timer..." << endl;

            // Build the frame text: ARQ:FRAME:<sequence bit>:<data>.
            string frameMessage = "ARQ:FRAME:" + to_string((long long)sequenceBit) + ":" + data;

            DWORD startTime = GetTickCount();       // remember the send time (ms) for the round-trip time
            sendLine(sock, frameMessage);           // SEND the frame to the server
            cout << "Sent: " << frameMessage << endl;
            cout << "Waiting for ACK " << sequenceBit << "..." << endl;

            // Wait for the ACK, but at most TIMEOUT ms.
            string response;
            int r = readLine(sock, pending, response, TIMEOUT);

            if (r < 0) {                            // server closed the connection
                cout << "\nConnection closed by the server." << endl;
                connectionLost = true;
                break;
            }
            if (r == 0) {
                // TIMEOUT: no ACK within TIMEOUT ms. 'acknowledged' stays false, so the loop sends the frame again.
                cout << "\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << endl;
                cout << "          TIMEOUT!" << endl;
                cout << "ACK " << sequenceBit << " not received within " << TIMEOUT << " ms." << endl;
                cout << "Retransmitting data..." << endl;
                cout << "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << endl;
                continue;
            }

            // An ACK line arrived: measure how long it took.
            DWORD elapsed = GetTickCount() - startTime;
            cout << "Response received after " << elapsed << " ms" << endl;

            // The ACK we want: same sequence bit as the frame we sent.
            string expectedACK = "ARQ:ACK:" + to_string((long long)sequenceBit);
            if (response == expectedACK) {
                cout << "Received: " << response << endl;
                cout << "ACK " << sequenceBit << " received." << endl;
                cout << "Data successfully delivered." << endl;
                acknowledged = true;                // leave the retransmission loop
            }
            // A WRONG (stale) ACK is ignored: acknowledged stays false, so the frame is sent again.
        }
        if (connectionLost) break;

        sequenceBit = 1 - sequenceBit;              // frame acknowledged: flip the bit (0 -> 1, 1 -> 0)
        Sleep(500);                                 // short pause so the output is easy to follow
    }

    sendLine(sock, "END");                          // tell the server there are no more frames

    cout << "\n=================================" << endl;
    cout << "All data transmitted successfully." << endl;
    cout << "=================================" << endl;

    closesocket(sock);                              // close the TCP connection (FIN packets are sent)
    WSACleanup();
    return 0;
}
