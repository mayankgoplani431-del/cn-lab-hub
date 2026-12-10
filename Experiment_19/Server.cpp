// Experiment 19: Multithreaded UDP Chat Application
//
// Problem Statement:
// To develop a multithreaded chat application using UDP sockets for message exchange between multiple clients
// and a server.
// File: Server.cpp
//
// BEGINNER NOTES:
// UDP chat server. UDP is connectionless: there is no handshake and no delivery guarantee, so the server keeps its own list of clients.
// Protocol (text datagrams, one message = one datagram, no end-of-line needed):
//     HELLO|name, MSG|name|text, EXIT|name from clients; WELCOME|name and MSG|name|text to clients.
// Because UDP keeps message boundaries (one sendto = one recvfrom), we do not need the '\n'
// that the TCP chat (Experiment 18) uses.
// Every received datagram is handled in its own thread (CreateThread = Windows thread in this
// MinGW; on Linux the usual choice is pthreads or std::thread).
//
// HOW TO COMPILE / RUN (VS Code terminal, PowerShell, inside the Experiment_19 folder):
//     g++ Server.cpp -o Server.exe -lws2_32
//     .\Server.exe            (start the server FIRST, leave it running; Ctrl+C stops it)
// Then start .\Client.exe in two other terminals (names Alice and Bob).

// PROGRAM MAP (read the code in this order):
//   1. main()           : WSAStartup -> socket -> bind -> loop { recvfrom -> start a thread }.
//   2. handleDatagram() : runs in its own thread for each datagram: HELLO / EXIT / MSG.
//   3. sendText()       : sends one datagram with sendto().
// The 'clients' array is the address book (IP+port -> name); a lock protects it.

#include <winsock2.h>   // Winsock: socket(), bind(), recvfrom(), sendto() ...
#include <windows.h>    // CreateThread, CRITICAL_SECTION
#include <iostream>
#include <string>
using namespace std;

const int PORT = 5019;              // UDP port the server listens on (clients send to this)
const int MAX_CLIENTS = 20;         // size of the address book

// Address book entry: one per joined client. UDP has no connections, so we remember who joined.
struct Entry {
    bool used;
    sockaddr_in addr;       // the client's IP + port
    string name;            // the client's chat name
};
Entry clients[MAX_CLIENTS];
CRITICAL_SECTION clientsLock;       // only one thread at a time may change the address book
SOCKET serverSock = INVALID_SOCKET;

// What one handler thread needs: who sent the datagram and what it said.
struct Job {
    sockaddr_in sender;
    string message;
};

// Helper: send a text message as ONE UDP datagram to the given address.
void sendText(const sockaddr_in& to, const string& text) {
    sendto(serverSock, text.c_str(), (int)text.size(), 0, (const sockaddr*)&to, sizeof(to));
}

// Two addresses are the same client when IP and port are equal.
bool sameAddr(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

// Find a client in the address book (-1 if it never joined).
int findClient(const sockaddr_in& a) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i].used && sameAddr(clients[i].addr, a)) return i;
    return -1;
}

// Runs in its OWN THREAD for every datagram: HELLO (join), EXIT (leave) or MSG (chat text).
DWORD WINAPI handleDatagram(LPVOID param) {
    Job* job = (Job*)param;
    const string& m = job->message;

    EnterCriticalSection(&clientsLock);

    if (m.compare(0, 6, "HELLO|") == 0) {                  // a new client registers
        string name = m.substr(6);
        int i = findClient(job->sender);
        if (i < 0) for (int k = 0; k < MAX_CLIENTS; k++) if (!clients[k].used) { i = k; break; }
        if (i >= 0) {
            clients[i].used = true;
            clients[i].addr = job->sender;
            clients[i].name = name;
            sendText(job->sender, "WELCOME|" + name);       // confirm with a WELCOME datagram
            cout << name << " joined the chat." << endl;
        }
    } else if (m.compare(0, 5, "EXIT|") == 0) {             // a client leaves
        int i = findClient(job->sender);
        if (i >= 0) {
            cout << clients[i].name << " left the chat." << endl;
            clients[i].used = false;
        }
    } else if (m.compare(0, 4, "MSG|") == 0) {              // a chat message: MSG|<name>|<text>
        size_t bar = m.find('|', 4);
        int me = findClient(job->sender);
        if (bar != string::npos && me >= 0) {               // ignore bad messages / unknown senders
            string name = clients[me].name;
            string text = m.substr(bar + 1);
            cout << name << ": " << text << endl;
            for (int i = 0; i < MAX_CLIENTS; i++)           // forward to every client except the sender
                if (clients[i].used && i != me) sendText(clients[i].addr, "MSG|" + name + "|" + text);
        }
    }

    LeaveCriticalSection(&clientsLock);
    delete job;
    return 0;
}

// Ctrl+C: close the socket so recvfrom() fails and main() can clean up.
BOOL WINAPI onCtrlC(DWORD type) {
    if (serverSock != INVALID_SOCKET) { closesocket(serverSock); serverSock = INVALID_SOCKET; }
    return TRUE;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { cout << "WSAStartup failed." << endl; return 1; }
    InitializeCriticalSection(&clientsLock);
    for (int i = 0; i < MAX_CLIENTS; i++) clients[i].used = false;

    // socket(): create a UDP socket.
    serverSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (serverSock == INVALID_SOCKET) { cout << "socket() failed." << endl; WSACleanup(); return 1; }

    // Ignore the harmless "connection reset" that Windows reports on a UDP socket when a client
    // has already gone away. (On Windows the port can be reused at once after the server stops;
    // we do not set SO_REUSEADDR because there it would let a second server steal the port.)
    DWORD bytes = 0;
    BOOL off = FALSE;
    WSAIoctl(serverSock, 0x9800000C /* SIO_UDP_CONNRESET */, &off, sizeof(off), NULL, 0, &bytes, NULL, NULL);

    // bind(): attach the socket to UDP port PORT.
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);
    if (bind(serverSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "bind() failed (error " << WSAGetLastError() << "): port " << PORT << " is already in use?" << endl;
        closesocket(serverSock); WSACleanup(); return 1;
    }
    SetConsoleCtrlHandler(onCtrlC, TRUE);

    cout << "UDP Chat Server started on port " << PORT << endl;
    cout << "Waiting for clients..." << endl;

    char buffer[4096];
    while (true) {
        sockaddr_in from;
        int fromLen = sizeof(from);
        // recvfrom(): BLOCKS until a datagram arrives from any client; 'from' = who sent it.
        int n = recvfrom(serverSock, buffer, sizeof(buffer), 0, (sockaddr*)&from, &fromLen);
        if (n == SOCKET_ERROR) {
            if (serverSock == INVALID_SOCKET) break;            // closed by Ctrl+C
            continue;                                           // ignore other small errors
        }
        // Copy the datagram into a job and give it to a new thread.
        Job* job = new Job;
        job->sender = from;
        job->message = string(buffer, n);
        HANDLE h = CreateThread(NULL, 0, handleDatagram, job, 0, NULL);
        if (h != NULL) CloseHandle(h); else delete job;
    }

    cout << "Server stopped." << endl;
    DeleteCriticalSection(&clientsLock);
    WSACleanup();
    return 0;
}
