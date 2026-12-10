// Experiment 5: One-Bit Sliding Window Protocol (Stop-and-Wait ARQ)
//
// Problem Statement:
// Write a program to simulate the One-Bit ARQ mode of the Sliding Window Protocol in peer-to-peer mode and
// demonstrate the captured packet traces using Wireshark.
// File: Server_ARQ.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal, which is PowerShell, opened inside this folder):
//   g++ Server_ARQ.cpp -o Server_ARQ.exe -lws2_32
//   .\Server_ARQ.exe            <- start the SERVER FIRST, it waits for the client on TCP port 5005
// Then in a second terminal (see Client_ARQ.cpp):  .\Client_ARQ.exe
//
// BEGINNER NOTES:
// One-Bit Sliding Window = Stop-and-Wait ARQ: the sender sends ONE frame, then waits for an ACK.
// Each frame carries a 1-bit sequence number (0 or 1, alternating). If the ACK does not arrive in time (timeout),
// the sender sends the SAME frame again. The receiver uses the bit to tell a new frame from a duplicate.
// Frame format sent over TCP:  ARQ:FRAME:<seqBit>:<data>     ACK format:  ARQ:ACK:<seqBit>
// PROTOCOL NOTE: every message is ONE line of plain text that ends with a newline character (\n).
// The receiver reads bytes until it sees the \n, so we always know where one message ends.
//
// This is the RECEIVER. It is the "server" side of the TCP socket:
//   socket() -> bind() -> listen() -> accept() -> recv() / send() -> closesocket()

#include <winsock2.h>   // Winsock: socket(), bind(), listen(), accept(), recv(), send(), closesocket()
#include <windows.h>    // Windows basics
#include <iostream>     // cout
#include <string>       // string
using namespace std;

const int PORT = 5005;  // Port number the server listens on. The client must use the same number.

// Reads bytes from the socket until a full text line (ending with \n) is available.
// 'pending' keeps bytes that were already received but belong to the next line.
// Returns 1 = got a line (without the \n), -1 = connection closed or error.
int readLine(SOCKET s, string &pending, string &line) {
    while (true) {
        size_t pos = pending.find('\n');            // is a complete line already in the buffer?
        if (pos != string::npos) {
            line = pending.substr(0, pos);          // take the text before the \n
            pending.erase(0, pos + 1);              // remove it from the buffer
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
            return 1;
        }
        char buf[512];
        int n = recv(s, buf, sizeof(buf), 0);       // recv() BLOCKS until some bytes arrive
        if (n <= 0) return -1;                      // 0 = client closed the connection, <0 = error
        pending.append(buf, n);                     // add the new bytes to the buffer and look again
    }
}

// Sends one text line (adds the \n at the end) with a single send() call.
void sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    send(s, msg.c_str(), (int)msg.size(), 0);
}

int main() {
    cout << unitbuf;                                // print every message at once (no buffering)

    // WSAStartup: must be called once before any socket function on Windows. 2.2 = Winsock version.
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Server Error: WSAStartup failed" << endl;
        return 1;
    }

    cout << "=================================" << endl;
    cout << "        1-BIT ARQ SERVER" << endl;
    cout << "=================================" << endl;

    // socket(): create a TCP socket (AF_INET = IPv4, SOCK_STREAM = TCP).
    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        cout << "Server Error: cannot create socket" << endl;
        WSACleanup();
        return 1;
    }

    // SO_REUSEADDR: lets us restart the server at once without "address already in use".
    BOOL yes = TRUE;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof(yes));

    // bind(): attach the socket to port 5005 on every network card of this PC (INADDR_ANY).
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

    // listen(): turn the socket into a "door" that waits for clients (queue of 1).
    listen(listenSock, 1);

    cout << "Server is listening on port " << PORT << "..." << endl;
    cout << "Waiting for client connection..." << endl;

    // accept(): BLOCKS until a client connects (the TCP 3-way handshake happens here).
    // It returns a NEW socket 'client' used to talk to that one client.
    sockaddr_in clientAddr;
    int clientLen = sizeof(clientAddr);
    SOCKET client = accept(listenSock, (sockaddr *)&clientAddr, &clientLen);
    if (client == INVALID_SOCKET) {
        cout << "Server Error: accept failed" << endl;
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }
    cout << "Client connected: /" << inet_ntoa(clientAddr.sin_addr) << endl;

    string pending;                                 // bytes received but not yet used
    int expectedBit = 0;                            // The sequence bit we expect next. Flips after every good frame.

    // Main loop: handle one frame per iteration until the client says END or disconnects.
    while (true) {
        string message;
        if (readLine(client, pending, message) < 0) break;   // client disconnected

        // The client sends END when it has no more data, so we stop.
        if (message == "END") {
            cout << "\nAll frames received." << endl;
            break;
        }

        cout << "\n---------------------------------" << endl;
        cout << "Received: " << message << endl;

        // Split the frame 'ARQ:FRAME:<bit>:<data>' at the first three ':' (the data may itself contain ':').
        size_t p1 = message.find(':');
        size_t p2 = (p1 == string::npos) ? string::npos : message.find(':', p1 + 1);
        size_t p3 = (p2 == string::npos) ? string::npos : message.find(':', p2 + 1);

        // Only process messages that really look like ARQ frames.
        if (p3 != string::npos && message.substr(0, p1) == "ARQ" && message.substr(p1 + 1, p2 - p1 - 1) == "FRAME") {
            int sequenceBit = atoi(message.substr(p2 + 1, p3 - p2 - 1).c_str());   // '0' or '1' text -> number
            string data = message.substr(p3 + 1);

            cout << "Data = " << data << endl;
            cout << "Sequence Bit = " << sequenceBit << endl;

            if (sequenceBit == expectedBit) {
                // Right sequence bit = a NEW frame: accept it and acknowledge it.
                cout << "Correct frame received. Delivering data: " << data << endl;

                // The ACK carries the same sequence bit as the frame being acknowledged.
                string ackMessage = "ARQ:ACK:" + to_string((long long)sequenceBit);
                sendLine(client, ackMessage);
                cout << "Sending ACK: " << ackMessage << endl;

                expectedBit = 1 - expectedBit;      // flip: 0 becomes 1, 1 becomes 0
            } else {
                // Wrong bit = a DUPLICATE frame (our earlier ACK was probably lost). Do not deliver the data again.
                cout << "Duplicate frame received. Discarding data: " << data << endl;
                string ackMessage = "ARQ:ACK:" + to_string((long long)sequenceBit);
                sendLine(client, ackMessage);       // re-send the ACK so the client can move on
                cout << "Re-sending ACK: " << ackMessage << endl;
            }
        }
        cout << "---------------------------------" << endl;
    }

    // Close both sockets and shut Winsock down: the port is free again at once.
    closesocket(client);
    closesocket(listenSock);
    WSACleanup();
    return 0;
}
