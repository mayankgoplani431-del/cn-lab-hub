// Experiment 19: Multithreaded UDP Chat Application
//
// Problem Statement:
// To develop a multithreaded chat application using UDP sockets for message exchange between multiple clients
// and a server.
// File: Client.cpp
//
// BEGINNER NOTES:
// UDP chat client. Run the Server FIRST, then start this Client (you can start several, each in its own window).
// Messages are sent at once; UDP gives no acknowledgement or delivery guarantee. Type 'exit' to leave.
// Protocol: text datagrams HELLO|name, MSG|name|text, EXIT|name (to the server); WELCOME|name, MSG|name|text (from it).
//
// THREADS: the main thread reads the keyboard and sends; a receiver thread made with CreateThread()
// (Windows threads in this MinGW; on Linux you would use pthreads/std::thread) waits for datagrams.
//
// HOW TO COMPILE / RUN (VS Code terminal, PowerShell, inside the Experiment_19 folder):
//     g++ Client.cpp -o Client.exe -lws2_32
//     .\Client.exe                 (server on this PC, 127.0.0.1)
//     .\Client.exe 192.168.1.5     (server on another PC: give ITS IP address, no source edit needed)

// PROGRAM MAP (read the code in this order):
//   1. main()           : ask name -> socket -> bind -> start receiverThread -> send HELLO -> keyboard loop.
//   2. receiverThread() : runs at the same time; recvfrom() and prints incoming chat messages.
//   3. sendText()       : sends one datagram to the server with sendto().

#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <string>
using namespace std;

const int PORT = 5019;                  // server UDP port (must match the server's 5019)

SOCKET sock = INVALID_SOCKET;           // our one UDP socket (sends and receives)
sockaddr_in server;                     // the server's address
string name;                            // our chat name
volatile bool quitting = false;         // set to true when we close the socket ourselves
CRITICAL_SECTION printLock;             // so that two threads do not mix their text

// Helper: send a text message as ONE UDP datagram to the server.
void sendText(const string& text) {
    sendto(sock, text.c_str(), (int)text.size(), 0, (const sockaddr*)&server, sizeof(server));
}

// The RECEIVER THREAD: waits for datagrams so messages appear even while you are typing.
DWORD WINAPI receiverThread(LPVOID) {
    char buffer[4096];
    while (true) {
        int n = recvfrom(sock, buffer, sizeof(buffer), 0, NULL, NULL);   // BLOCKS until a datagram arrives
        if (n == SOCKET_ERROR) {
            if (quitting) return 0;                                      // normal at exit
            if (WSAGetLastError() == WSAECONNRESET) continue;            // harmless on UDP
            EnterCriticalSection(&printLock);
            cout << "Receiver stopped: error " << WSAGetLastError() << endl;
            LeaveCriticalSection(&printLock);
            return 0;
        }
        string m(buffer, n);
        EnterCriticalSection(&printLock);
        if (m.compare(0, 8, "WELCOME|") == 0) {
            cout << "Connected to UDP chat as " << name << endl;
        } else if (m.compare(0, 4, "MSG|") == 0) {              // MSG|<name>|<text>
            size_t bar = m.find('|', 4);
            if (bar != string::npos) {
                cout << "\n[" << m.substr(4, bar - 4) << "]: " << m.substr(bar + 1) << endl;
                cout << "You: " << flush;
            }
        }
        LeaveCriticalSection(&printLock);
    }
}

int main(int argc, char* argv[]) {
    // Server address: first command-line argument, default 127.0.0.1 (this same PC).
    string host = (argc > 1) ? argv[1] : "127.0.0.1";

    cout << "Enter client name: " << flush;
    getline(cin, name);

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { cout << "WSAStartup failed." << endl; return 1; }

    // Fill in the server's address (IP + port).
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr(host.c_str());
    if (server.sin_addr.s_addr == INADDR_NONE) {            // not a dotted IP: try it as a host name
        hostent* he = gethostbyname(host.c_str());
        if (he == NULL) { cout << "Unknown server address: " << host << endl; WSACleanup(); return 1; }
        server.sin_addr = *(in_addr*)he->h_addr_list[0];
    }

    // socket(): one UDP socket for both sending and receiving. No connect(), no handshake.
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) { cout << "socket() failed." << endl; WSACleanup(); return 1; }

    // bind() to port 0 = "any free local port": the OS chooses our port.
    sockaddr_in local;
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = 0;
    if (bind(sock, (sockaddr*)&local, sizeof(local)) == SOCKET_ERROR) {
        cout << "bind() failed (error " << WSAGetLastError() << ")." << endl;
        closesocket(sock); WSACleanup(); return 1;
    }

    // Do not report "connection reset" when the server is not running (UDP quirk on Windows).
    DWORD bytes = 0;
    BOOL off = FALSE;
    WSAIoctl(sock, 0x9800000C /* SIO_UDP_CONNRESET */, &off, sizeof(off), NULL, 0, &bytes, NULL, NULL);

    InitializeCriticalSection(&printLock);

    // Start the receiver thread.
    HANDLE receiver = CreateThread(NULL, 0, receiverThread, NULL, 0, NULL);

    // Register with the server by sending HELLO|<name>.
    sendText("HELLO|" + name);

    cout << "Type messages. Enter exit to leave." << endl;

    // Main thread: read a line from the keyboard and send it.
    while (true) {
        EnterCriticalSection(&printLock);
        cout << "You: " << flush;
        LeaveCriticalSection(&printLock);

        string message;
        if (!getline(cin, message)) message = "exit";         // end of input = leave
        if (message == "exit" || message == "EXIT" || message == "Exit") {
            sendText("EXIT|" + name);                         // tell the server and leave
            break;
        }
        // Send immediately. UDP gives no ACK, so we do not wait.
        sendText("MSG|" + name + "|" + message);
    }

    // Close the socket; the receiver thread's recvfrom() then fails and the thread ends.
    quitting = true;
    closesocket(sock);
    WaitForSingleObject(receiver, 2000);
    CloseHandle(receiver);
    DeleteCriticalSection(&printLock);
    WSACleanup();
    return 0;
}
