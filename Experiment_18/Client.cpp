// Experiment 18: Multithreaded TCP Chat Application
//
// Problem Statement:
// To develop a multithreaded chat application using TCP sockets that enables clients to exchange messages
// through a server.
// File: Client.cpp
//
// BEGINNER NOTES:
// Client side of the TCP chat. Run the Server FIRST, then start this Client (you can start several, each in its own window).
// After sending a message, the client waits for an ACK from the server (about 10 s) before the next message can be sent.
// Type 'exit' to leave.
// Protocol: text lines ending with '\n' (HELLO|name, MSG|seq|text; replies WELCOME|name, MSG|name|text, ACK|seq, BUSY|seq).
//
// THREADS: one thread (the main one) reads the keyboard and sends; a second thread, made with
// CreateThread() (Windows threads in this MinGW; on Linux you would use pthreads/std::thread),
// receives messages at the same time.
//
// HOW TO COMPILE / RUN (VS Code terminal, PowerShell, inside the Experiment_18 folder):
//     g++ Client.cpp -o Client.exe -lws2_32
//     .\Client.exe                 (server on this PC, 127.0.0.1)
//     .\Client.exe 192.168.1.5     (server on another PC: give ITS IP address, no source edit needed)

// PROGRAM MAP (read the code in this order):
//   1. main()           : ask name -> socket -> connect -> start receiverThread -> keyboard loop.
//   2. receiverThread() : runs at the same time; prints chat lines and tells main() when ACK/BUSY arrives.
//   3. sendLine()       : writes ONE text line (ending with a new-line character) to the server.
// main() waits on an 'event' (a flag) that the receiver thread sets when the reply for our message arrives.

#include <winsock2.h>   // Winsock functions
#include <windows.h>    // CreateThread, CRITICAL_SECTION, events
#include <iostream>
#include <string>
using namespace std;

const int PORT = 5018;                  // server port (must match the server's 5018)

SOCKET sock = INVALID_SOCKET;           // connection to the server
string name;                            // our chat name
CRITICAL_SECTION responseLock;          // protects the two variables below
int lastResponseSequence = 0;           // number of the last ACK/BUSY reply received
string lastResponseType = "";           // type of the last reply: ACK or BUSY
volatile bool quitting = false;       // set to true when WE close the connection
HANDLE responseEvent;                   // the receiver thread signals it when ACK/BUSY arrives
CRITICAL_SECTION printLock;             // so that two threads do not mix their text

// Send one line (text + '\n') to the server.
void sendLine(const string& text) {
    string line = text + "\n";
    int sent = 0;
    while (sent < (int)line.size()) {
        int n = send(sock, line.c_str() + sent, (int)line.size() - sent, 0);
        if (n == SOCKET_ERROR) return;
        sent += n;
    }
}

// The RECEIVER THREAD: reads lines from the server for the whole life of the program.
DWORD WINAPI receiverThread(LPVOID) {
    string buffer;
    char tmp[1024];
    while (true) {
        int n = recv(sock, tmp, sizeof(tmp), 0);        // BLOCKS until bytes arrive
        if (n <= 0) {
            if (quitting) return 0;                     // we closed it ourselves: say nothing
            EnterCriticalSection(&printLock);
            cout << "Server connection closed." << endl;
            LeaveCriticalSection(&printLock);
            return 0;
        }
        buffer.append(tmp, n);
        size_t pos;
        while ((pos = buffer.find('\n')) != string::npos) {     // cut out every complete line
            string line = buffer.substr(0, pos);
            buffer.erase(0, pos + 1);
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);

            if (line.compare(0, 4, "ACK|") == 0 || line.compare(0, 5, "BUSY|") == 0) {
                // Store the reply and wake up the main thread that is waiting.
                size_t bar = line.find('|');
                EnterCriticalSection(&responseLock);
                lastResponseType = line.substr(0, bar);
                lastResponseSequence = atoi(line.substr(bar + 1).c_str());
                LeaveCriticalSection(&responseLock);
                SetEvent(responseEvent);
            } else if (line.compare(0, 4, "MSG|") == 0) {
                // A chat message from another user: MSG|<name>|<text>.
                size_t bar = line.find('|', 4);
                if (bar != string::npos) {
                    EnterCriticalSection(&printLock);
                    cout << "\n[" << line.substr(4, bar - 4) << "]: " << line.substr(bar + 1) << endl;
                    LeaveCriticalSection(&printLock);
                }
            } else if (line.compare(0, 8, "WELCOME|") == 0) {
                EnterCriticalSection(&printLock);
                cout << "Connected as " << name << endl;
                LeaveCriticalSection(&printLock);
            }
        }
    }
}

int main(int argc, char* argv[]) {
    // Server address: first command-line argument, default 127.0.0.1 (this same PC).
    string host = (argc > 1) ? argv[1] : "127.0.0.1";

    cout << "Enter client name: " << flush;
    getline(cin, name);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { cout << "WSAStartup failed." << endl; return 1; }

    // socket(): create a TCP socket.
    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) { cout << "socket() failed." << endl; WSACleanup(); return 1; }

    // Fill in the server's address (IP + port).
    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr(host.c_str());
    if (server.sin_addr.s_addr == INADDR_NONE) {            // not a dotted IP: try it as a host name
        hostent* he = gethostbyname(host.c_str());
        if (he == NULL) { cout << "Unknown server address: " << host << endl; WSACleanup(); return 1; }
        server.sin_addr = *(in_addr*)he->h_addr_list[0];
    }

    // connect(): TCP 3-way handshake with the server.
    if (connect(sock, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Could not connect to " << host << ":" << PORT
             << " (error " << WSAGetLastError() << "). Is the server running?" << endl;
        closesocket(sock); WSACleanup(); return 1;
    }

    InitializeCriticalSection(&responseLock);
    InitializeCriticalSection(&printLock);
    responseEvent = CreateEvent(NULL, TRUE, FALSE, NULL);   // manual-reset event, starts "not set"

    // Introduce ourselves to the server: HELLO|<name>.
    sendLine("HELLO|" + name);

    // Start the separate RECEIVER thread so incoming messages appear while you type.
    HANDLE receiver = CreateThread(NULL, 0, receiverThread, NULL, 0, NULL);

    int sequence = 0;               // message counter: each message gets the next number
    cout << "Send a message. Type exit to quit." << endl;

    // Main thread: read a line from the keyboard and send it.
    while (true) {
        EnterCriticalSection(&printLock);
        cout << "You: " << flush;
        LeaveCriticalSection(&printLock);

        string message;
        if (!getline(cin, message)) break;              // end of input = leave
        if (message == "exit" || message == "EXIT" || message == "Exit") break;

        sequence++;

        // Clear the previous reply before sending.
        EnterCriticalSection(&responseLock);
        lastResponseSequence = 0;
        lastResponseType = "";
        LeaveCriticalSection(&responseLock);
        ResetEvent(responseEvent);

        sendLine("MSG|" + to_string((long long)sequence) + "|" + message);
        cout << "Waiting for server response..." << endl;

        // Wait until the receiver thread reports the ACK/BUSY for THIS message number.
        while (true) {
            WaitForSingleObject(responseEvent, INFINITE);
            EnterCriticalSection(&responseLock);
            int seq = lastResponseSequence;
            string type = lastResponseType;
            LeaveCriticalSection(&responseLock);
            if (seq != sequence) { ResetEvent(responseEvent); continue; }

            if (type == "ACK") {
                cout << "ACK received for message " << sequence << ". You may send the next message." << endl;
            } else {
                cout << "MESSAGE REJECTED: Server is busy waiting for another message's ACK." << endl;
                cout << "Please try sending again." << endl;
            }
            break;
        }
    }

    // Close the TCP connection (sends FIN); the receiver thread then ends.
    quitting = true;
    shutdown(sock, SD_BOTH);
    closesocket(sock);
    WaitForSingleObject(receiver, 2000);
    CloseHandle(receiver);
    CloseHandle(responseEvent);
    DeleteCriticalSection(&responseLock);
    DeleteCriticalSection(&printLock);
    WSACleanup();
    return 0;
}
