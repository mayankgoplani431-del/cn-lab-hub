// Experiment 18: Multithreaded TCP Chat Application
//
// Problem Statement:
// To develop a multithreaded chat application using TCP sockets that enables clients to exchange messages
// through a server.
// File: Server.cpp
//
// BEGINNER NOTES:
// Server side of a TCP chat. Each client is served by its own thread. Messages are relayed to all other clients.
// Protocol (text lines, every line ends with a new-line character '\n'):
//     HELLO|name  ->  WELCOME|name ;  MSG|seq|text  ->  server sends ACK|seq (after 10 s) or BUSY|seq.
// Only ONE message may be 'in flight' at a time for the whole chat; others get BUSY.
// TCP is a byte stream (it has no message boundaries), so we end every message with '\n' and the
// receiver reads bytes until it sees '\n'. That is our simple replacement for Java's readLine().
//
// THREADS: this MinGW compiler uses Windows threads, so we create them with CreateThread().
// (On Linux the usual choice is pthreads or std::thread; the idea is exactly the same.)
//
// HOW TO COMPILE / RUN (VS Code terminal, PowerShell, inside the Experiment_18 folder):
//     g++ Server.cpp -o Server.exe -lws2_32
//     .\Server.exe            (start the server FIRST, leave it running; Ctrl+C stops it)
// Then start .\Client.exe in two other terminals (names Alice and Bob).

// PROGRAM MAP (read the code in this order):
//   1. main()          : WSAStartup -> socket -> bind -> listen -> accept (in a loop).
//   2. clientThread()  : runs once per client, in its own thread; reads that client's lines.
//   3. readLine() / sendLine() : read / write ONE text line on a TCP socket.
//   4. broadcast()     : copy a message to all the other clients.
// Windows locks (CRITICAL_SECTION) stop two threads from changing shared data at the same time.

#include <winsock2.h>   // Winsock: socket(), bind(), listen(), accept(), send(), recv() ...
#include <windows.h>    // CreateThread, CRITICAL_SECTION, Sleep
#include <iostream>     // cout
#include <string>       // string
using namespace std;

const int PORT = 5018;              // TCP port the server listens on (clients connect to this)
const int ACK_DELAY_MS = 10000;     // the server waits 10 seconds before it ACKs a message
const int MAX_CLIENTS = 20;         // size of the client list

// One record per connected client.
struct ClientInfo {
    SOCKET sock;        // this client's connection
    string name;        // the client's chat name
    string buffer;      // bytes received but not yet cut into lines
};

ClientInfo* clients[MAX_CLIENTS];   // list of connected clients (NULL = empty slot)
CRITICAL_SECTION clientsLock;       // only one thread at a time may use the list
CRITICAL_SECTION globalLock;        // protects the 'messagePending' flag
bool messagePending = false;        // true while one message waits for its ACK; others get BUSY
SOCKET listenSock = INVALID_SOCKET; // the listening socket

// Send one line (text + '\n') to a client.
void sendLine(SOCKET s, const string& text) {
    string line = text + "\n";
    int sent = 0;
    while (sent < (int)line.size()) {
        int n = send(s, line.c_str() + sent, (int)line.size() - sent, 0);
        if (n == SOCKET_ERROR) return;      // connection broken
        sent += n;
    }
}

// Read one line from a client. Returns 1 = line read, 0 = client closed normally, -1 = error.
int readLine(ClientInfo* c, string& line) {
    while (true) {
        size_t pos = c->buffer.find('\n');
        if (pos != string::npos) {                    // a full line is already in the buffer
            line = c->buffer.substr(0, pos);
            c->buffer.erase(0, pos + 1);
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
            return 1;
        }
        char tmp[1024];
        int n = recv(c->sock, tmp, sizeof(tmp), 0);   // BLOCKS until bytes arrive
        if (n == 0) return 0;                         // client closed the connection
        if (n < 0) return -1;                         // connection error / reset
        c->buffer.append(tmp, n);
    }
}

// Send a message to every connected client except the sender.
void broadcast(const string& message, ClientInfo* sender) {
    EnterCriticalSection(&clientsLock);
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i] != NULL && clients[i] != sender) sendLine(clients[i]->sock, message);
    LeaveCriticalSection(&clientsLock);
}

// This function runs in its OWN THREAD, one thread per client.
DWORD WINAPI clientThread(LPVOID param) {
    ClientInfo* me = (ClientInfo*)param;
    string line;
    me->name = "Unknown";
    bool error = false;

    // The first line must be HELLO|<name>.
    if (readLine(me, line) == 1 && line.compare(0, 6, "HELLO|") == 0) {
        me->name = line.substr(6);

        EnterCriticalSection(&clientsLock);
        for (int i = 0; i < MAX_CLIENTS; i++)
            if (clients[i] == NULL) { clients[i] = me; break; }     // add to the shared list
        LeaveCriticalSection(&clientsLock);

        sendLine(me->sock, "WELCOME|" + me->name);
        cout << me->name << " joined the chat." << endl;

        // Read this client's messages until it disconnects.
        while (true) {
            int r = readLine(me, line);
            if (r <= 0) { error = (r < 0); break; }

            // Message format: MSG|<sequence>|<text>
            if (line.compare(0, 4, "MSG|") != 0) continue;
            size_t bar = line.find('|', 4);
            if (bar == string::npos) continue;
            int sequence = atoi(line.substr(4, bar - 4).c_str());
            string message = line.substr(bar + 1);
            string seqText = line.substr(4, bar - 4);

            // Atomically check and set the global 'busy' flag.
            EnterCriticalSection(&globalLock);
            if (messagePending) {
                LeaveCriticalSection(&globalLock);
                sendLine(me->sock, "BUSY|" + seqText);
                cout << "Rejected message from " << me->name << ": another message awaits ACK." << endl;
                continue;
            }
            messagePending = true;          // this client now owns the pending message
            LeaveCriticalSection(&globalLock);

            cout << me->name << " sent: " << message << endl;
            broadcast("MSG|" + me->name + "|" + message, me);       // forward to the OTHER clients
            cout << "Global chat locked for 10 seconds." << endl;

            Sleep(ACK_DELAY_MS);                                    // simulate slow delivery

            sendLine(me->sock, "ACK|" + seqText);                   // application-level ACK
            cout << "ACK sent to " << me->name << " for message " << sequence << endl;

            EnterCriticalSection(&globalLock);
            messagePending = false;                                 // allow the next message
            LeaveCriticalSection(&globalLock);
            cout << "Global chat unlocked." << endl;
        }
        if (error) cout << me->name << " disconnected." << endl;
    }

    // Clean up when this client leaves.
    EnterCriticalSection(&clientsLock);
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i] == me) clients[i] = NULL;
    LeaveCriticalSection(&clientsLock);
    closesocket(me->sock);
    delete me;
    return 0;
}

// Ctrl+C: close the listening socket so accept() fails and main() can clean up.
BOOL WINAPI onCtrlC(DWORD type) {
    if (listenSock != INVALID_SOCKET) { closesocket(listenSock); listenSock = INVALID_SOCKET; }
    return TRUE;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { cout << "WSAStartup failed." << endl; return 1; }
    InitializeCriticalSection(&clientsLock);
    InitializeCriticalSection(&globalLock);
    for (int i = 0; i < MAX_CLIENTS; i++) clients[i] = NULL;

    // 1) socket(): create a TCP socket.
    listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) { cout << "socket() failed." << endl; WSACleanup(); return 1; }

    // NOTE: on Windows the port can be reused at once after the server stops (no TIME_WAIT problem
    // for a listening socket). We do NOT set SO_REUSEADDR here, because on Windows it would let a
    // second server steal the port instead of giving the "port already in use" error.

    // 2) bind(): attach the socket to port PORT on all addresses of this PC.
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);
    if (bind(listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "bind() failed (error " << WSAGetLastError() << "): port " << PORT << " is already in use?" << endl;
        closesocket(listenSock); WSACleanup(); return 1;
    }

    // 3) listen(): mark the socket as a server socket.
    if (listen(listenSock, 5) == SOCKET_ERROR) {
        cout << "listen() failed." << endl; closesocket(listenSock); WSACleanup(); return 1;
    }
    SetConsoleCtrlHandler(onCtrlC, TRUE);

    cout << "TCP Chat Server started on port " << PORT << endl;
    cout << "Waiting for clients..." << endl;

    // 4) accept(): wait for clients forever; one new thread per client.
    while (true) {
        SOCKET s = accept(listenSock, NULL, NULL);      // BLOCKS until a client connects (TCP handshake)
        if (s == INVALID_SOCKET) break;                 // listening socket was closed (Ctrl+C)
        cout << "New client connected." << endl;

        ClientInfo* c = new ClientInfo;
        c->sock = s;
        HANDLE h = CreateThread(NULL, 0, clientThread, c, 0, NULL);   // start the client's thread
        if (h != NULL) CloseHandle(h);                  // we do not wait for it
    }

    cout << "Server stopped." << endl;
    DeleteCriticalSection(&clientsLock);
    DeleteCriticalSection(&globalLock);
    WSACleanup();
    return 0;
}
