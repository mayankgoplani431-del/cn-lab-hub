// Experiment 10b: TCP Berkeley Sockets for Hello Message and File Transfer
//
// Problem Statement:
// To implement client-server communication using TCP Berkeley sockets for exchanging
// b. File Transfer
// File: ServerTCP.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal = PowerShell, inside this folder):
//   Compile :  g++ ServerTCP.cpp -o ServerTCP.exe -lws2_32
//   Run     :  .\ServerTCP.exe          (start the SERVER FIRST, then ClientTCP in a second terminal)
//   Port    :  3311
//
// BEGINNER NOTES:
// TCP file transfer server. The client sends a file name -> the server answers one of three replies:
//     UNSUPPORTED_TYPE            (image / audio / video / exe ... is refused)
//     FILE_NOT_FOUND              (no such file in the server's folder)
//     FILE_FOUND <size>           (then exactly <size> bytes of the file follow)
// Run order: 1) put the file you want to send (e.g. notes.txt) in the SAME folder you start the server from
// 2) start ServerTCP FIRST  3) start ClientTCP in a second window and type the file name.
//
// OUR SIMPLE PROTOCOL (text lines + raw bytes):
//   client -> server :  file name followed by '\n'                 e.g. "notes.txt\n"
//   server -> client :  one status line ending with '\n'           e.g. "FILE_FOUND 11092\n"
//                       then, only for FILE_FOUND, the raw file bytes (exactly as many as the size says)
//   client -> server :  "stop\n" ends the session.
//
// BERKELEY SOCKET CALLS USED BY A TCP SERVER, in this order:
//   WSAStartup -> socket -> bind -> listen -> accept -> recv / send ... -> closesocket -> WSACleanup

#include <winsock2.h>   // Windows socket functions
#include <iostream>     // cout
#include <fstream>      // ifstream: reading the file from disk
#include <cstring>      // memset
#include <string>       // string
#include <vector>       // vector of extensions
using namespace std;

const int PORT = 3311;          // the port the server listens on (the client uses the same number)
const int BUFFER_SIZE = 4096;   // the file is read from disk and sent in pieces of 4 KB

// Read ONE text line from the socket (up to '\n'). Returns false if the other side closed the connection.
bool recvLine(SOCKET s, string &line) {
    line = "";
    char c;
    while (true) {
        int n = recv(s, &c, 1, 0);
        if (n <= 0) return false;
        if (c == '\n') break;
        if (c != '\r') line += c;
    }
    return true;
}

// Send "len" bytes (send() may send fewer bytes than asked, so we loop until all are sent).
bool sendAll(SOCKET s, const char *data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

// Send one text line (text + '\n').
bool sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    return sendAll(s, msg.c_str(), (int)msg.size());
}

// Remove spaces at both ends of a string.
string trim(const string &t) {
    size_t a = t.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = t.find_last_not_of(" \t\r\n");
    return t.substr(a, b - a + 1);
}

// Make a string lower case (so '.TXT' and '.txt' are the same).
string toLower(string t) {
    for (size_t i = 0; i < t.size(); i++) t[i] = (char)tolower((unsigned char)t[i]);
    return t;
}

// Does the string "t" end with "suffix"?
bool endsWith(const string &t, const string &suffix) {
    return t.size() >= suffix.size() && t.compare(t.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Returns true only for allowed document/text file types, decided by the file extension.
bool isDocumentOrTextFile(const string &fileName) {
    string lowerName = toLower(trim(fileName));

    // BLOCKED extensions (audio, video, images, executables, archives).
    const char *blocked[] = {".mp3", ".wav", ".aac", ".flac", ".ogg", ".wma", ".m4a", ".mp4", ".mkv", ".avi",
        ".mov", ".wmv", ".flv", ".webm", ".3gp", ".jpg", ".jpeg", ".png", ".gif", ".bmp", ".webp", ".svg", ".tiff", ".ico",
        ".exe", ".bin", ".iso", ".dll", ".zip", ".rar", ".7z", ".tar", ".gz", ".apk"};
    for (size_t i = 0; i < sizeof(blocked) / sizeof(blocked[0]); i++)
        if (endsWith(lowerName, blocked[i])) return false;

    // ALLOWED extensions (documents and text).
    const char *allowed[] = {".txt", ".pdf", ".docx", ".doc", ".rtf", ".odt", ".csv", ".tsv", ".md", ".log", ".json",
        ".xml", ".html"};
    for (size_t i = 0; i < sizeof(allowed) / sizeof(allowed[0]); i++)
        if (endsWith(lowerName, allowed[i])) return true;

    // Unknown type: reject.
    return false;
}

// Sends: "FILE_FOUND <size>\n", then the file bytes in 4096-byte pieces.
void sendFile(SOCKET client, ifstream &in, const string &requestedName, long long fileSize) {
    cout << "File found (" << fileSize << " bytes). Sending metadata to client..." << endl;
    // Protocol step 1: status line with the file size, so the client knows how many bytes to expect.
    sendLine(client, "FILE_FOUND " + to_string(fileSize));

    // Protocol step 2: the file bytes, piece by piece.
    vector<char> buffer(BUFFER_SIZE);
    long long totalSent = 0;
    while (in) {
        in.read(&buffer[0], BUFFER_SIZE);          // read up to 4096 bytes from the file
        int got = (int)in.gcount();                // how many bytes were really read
        if (got <= 0) break;
        if (!sendAll(client, &buffer[0], got)) break;
        totalSent += got;
    }
    cout << "File '" << requestedName << "' transferred successfully (" << totalSent << " bytes sent).\n" << endl;
}

// Handles ONE request: checks the file type, checks the file exists, then replies.
void handleRequest(SOCKET client, const string &requestedName) {
    cout << "Client requested file: " << requestedName << endl;

    // Check the file type. Images, audio, video and executables are refused.
    if (!isDocumentOrTextFile(requestedName)) {
        cout << "[REJECTED] '" << requestedName << "' is not a supported document/text format." << endl;
        cout << "           (Images, audio, video, and executable binaries are blocked)" << endl;
        sendLine(client, "UNSUPPORTED_TYPE");
        return;
    }

    // Open the file in the folder where the server was started (binary mode = bytes unchanged).
    ifstream in(requestedName.c_str(), ios::binary);
    if (in.is_open()) {
        in.seekg(0, ios::end);                     // jump to the end to learn the size
        long long fileSize = (long long)in.tellg();
        in.seekg(0, ios::beg);                     // back to the start
        if (fileSize >= 0) {
            sendFile(client, in, requestedName, fileSize);
            return;
        }
    }
    cout << "File '" << requestedName << "' not found on server." << endl;
    sendLine(client, "FILE_NOT_FOUND");
}

int main() {
    // 1) Start Winsock.
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    // 2) socket(): create a TCP socket.
    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        cout << "socket() failed, error " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }
    // Allow the port to be reused immediately after the program ends.
    int yes = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

    // 3) bind(): attach the socket to the port on all network cards (INADDR_ANY).
    sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));         // clear the structure first (all fields = 0)
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);
    if (bind(listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "Bind error: port " << PORT << " is already in use (close the old server). Error " << WSAGetLastError() << endl;
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    // 4) listen(): start waiting for clients.
    listen(listenSock, 5);
    cout << "=================================================" << endl;
    cout << "    DOCUMENT & TEXT FILE TRANSFER SERVER (TCP)" << endl;
    cout << "=================================================" << endl;
    cout << "Server listening on port " << PORT << "..." << endl;
    cout << "Allowed formats: .txt, .pdf, .docx, .doc, .csv, .md, .log, .rtf" << endl;
    cout << "Blocked formats: Images, Videos, Audio, Executables" << endl;
    cout << "Waiting for client connection...\n" << endl;

    // 5) accept(): BLOCKS until a client connects. Also learns the client's address.
    sockaddr_in clientAddr;
    int clientLen = sizeof(clientAddr);
    SOCKET client = accept(listenSock, (sockaddr*)&clientAddr, &clientLen);
    if (client == INVALID_SOCKET) {
        cout << "accept() failed, error " << WSAGetLastError() << endl;
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }
    cout << "Client connected from: /" << inet_ntoa(clientAddr.sin_addr) << "\n" << endl;

    // Loop: handle one file request per iteration until the client sends 'stop'.
    while (true) {
        string requestedName;
        if (!recvLine(client, requestedName)) {
            cout << "Server Error: connection to the client was lost." << endl;
            break;
        }
        // 'stop' means the client wants to end.
        if (toLower(trim(requestedName)) == "stop") {
            cout << "\nClient requested termination ('stop'). Closing connection..." << endl;
            break;
        }
        handleRequest(client, requestedName);
    }

    // Close everything (TCP FIN) and shut Winsock down.
    closesocket(client);
    closesocket(listenSock);
    WSACleanup();
    cout << "Server shut down successfully." << endl;
    return 0;
}
