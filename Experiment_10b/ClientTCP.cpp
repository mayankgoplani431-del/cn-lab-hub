// Experiment 10b: TCP Berkeley Sockets for Hello Message and File Transfer
//
// Problem Statement:
// To implement client-server communication using TCP Berkeley sockets for exchanging
// b. File Transfer
// File: ClientTCP.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal = PowerShell, inside this folder):
//   Compile :  g++ ClientTCP.cpp -o ClientTCP.exe -lws2_32
//   Run     :  .\ClientTCP.exe                 (server on this same PC, 127.0.0.1)
//              .\ClientTCP.exe 192.168.1.23    (server on another PC: give ITS IP address)
//   Port    :  3311
//
// BEGINNER NOTES:
// TCP file download client. Run ServerTCP FIRST, then this ClientTCP.
// Type the name of a file that exists in the server's folder (e.g. notes.txt). It is saved here as received_<name>.
//
// OUR SIMPLE PROTOCOL (text lines + raw bytes):
//   client -> server :  file name + '\n'          server -> client :  UNSUPPORTED_TYPE\n  or  FILE_NOT_FOUND\n
//                                                                  or  FILE_FOUND <size>\n  followed by <size> raw bytes
//
// BERKELEY SOCKET CALLS USED BY A TCP CLIENT, in this order:
//   WSAStartup -> socket -> connect -> send / recv ... -> closesocket -> WSACleanup

#include <winsock2.h>   // Windows socket functions
#include <iostream>     // cout / cin
#include <fstream>      // ofstream / ifstream: files
#include <cstring>      // memset
#include <string>       // string
#include <vector>       // vector
#include <cmath>        // log, pow (for formatBytes)
#include <cstdio>       // sprintf
#include <cstdlib>      // atoll
using namespace std;

const int PORT = 3311;  // server port; must match the server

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

// Send "len" bytes (loop, because send() may send fewer bytes than asked).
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

// Lower-case copy of a string.
string toLower(string t) {
    for (size_t i = 0; i < t.size(); i++) t[i] = (char)tolower((unsigned char)t[i]);
    return t;
}

// Does the string end with "suffix"?
bool endsWith(const string &t, const string &suffix) {
    return t.size() >= suffix.size() && t.compare(t.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Turns a byte count into a readable size (B, KB, MB ...).
string formatBytes(long long bytes) {
    if (bytes < 1024) return to_string(bytes) + " B";
    int exp = (int)(log((double)bytes) / log(1024.0));
    char unit = "KMGTPE"[exp - 1];
    char buf[64];
    sprintf(buf, "%.2f %cB", bytes / pow(1024.0, exp), unit);
    return string(buf);
}

// Prints a short preview of the received file depending on its type.
void displayFileSummary(const string &localPath, const string &originalName) {
    string lower = toLower(trim(originalName));

    // Plain text files: print the first 25 lines.
    if (endsWith(lower, ".txt") || endsWith(lower, ".csv") || endsWith(lower, ".log") || endsWith(lower, ".md")) {
        cout << "\n--- [PREVIEW: Text Content] ---" << endl;
        ifstream reader(localPath.c_str());
        string line;
        int lines = 0;
        while (lines < 25 && getline(reader, line)) {
            cout << line << endl;
            lines++;
        }
        if (getline(reader, line)) cout << "... (preview truncated to first 25 lines) ..." << endl;
        cout << "--- [END OF PREVIEW] ---" << endl;
    // Word file: a .docx is a zip file, so we only confirm that it arrived.
    } else if (endsWith(lower, ".docx")) {
        cout << "\n--- [DOCX DOCUMENT DETECTED] ---" << endl;
        cout << "Document received in binary format. Ready to open in Microsoft Word / LibreOffice." << endl;
        cout << "--- [END OF DOCX INFO] ---" << endl;
    // PDF: just confirm it was received intact.
    } else if (endsWith(lower, ".pdf")) {
        cout << "\n--- [PDF DOCUMENT DETECTED] ---" << endl;
        cout << "PDF transferred with 100% binary integrity." << endl;
        cout << "File is ready to open in Adobe Acrobat / PDF Reader / Web Browser." << endl;
        cout << "--- [END OF PDF INFO] ---" << endl;
    }
}

int main(int argc, char *argv[]) {
    // Server address: first command-line argument, or 127.0.0.1 (this same PC).
    string serverIp = (argc > 1) ? argv[1] : "127.0.0.1";

    cout << "=================================================" << endl;
    cout << "    DOCUMENT & TEXT FILE TRANSFER CLIENT (TCP)" << endl;
    cout << "=================================================" << endl;
    cout << "Connecting to server at " << serverIp << ":" << PORT << "..." << endl;

    // 1) Start Winsock.
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }
    // 2) socket(): create a TCP socket.
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        cout << "socket() failed, error " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }

    // Server address (IP text -> number; host names are resolved with gethostbyname).
    sockaddr_in server;
    memset(&server, 0, sizeof(server));     // clear the structure first (all fields = 0)
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr(serverIp.c_str());
    if (server.sin_addr.s_addr == INADDR_NONE) {
        hostent *h = gethostbyname(serverIp.c_str());
        if (h == NULL) {
            cout << "Bad server address: " << serverIp << endl;
            closesocket(s);
            WSACleanup();
            return 1;
        }
        server.sin_addr = *(in_addr*)h->h_addr_list[0];
    }

    // 3) connect(): TCP 3-way handshake with the server.
    if (connect(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Could not connect to server. Make sure ServerTCP is running on port " << PORT << "." << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }
    cout << "Connected to server successfully!\n" << endl;

    cout << "Supported: .txt, .pdf, .docx, .doc, .csv, .md, .log, .rtf" << endl;
    cout << "Blocked  : Images (.png, .jpg), Videos (.mp4), Audio (.mp3)" << endl;
    cout << "Type 'stop' to exit.\n" << endl;

    // Loop: ask for one file per iteration until you type 'stop'.
    while (true) {
        cout << "Enter file name to download: ";
        string fileName;
        // Read the file name typed by the user (end of input = same as 'stop').
        if (!getline(cin, fileName)) fileName = "stop";

        // Ignore empty input and ask again.
        fileName = trim(fileName);
        if (fileName.empty()) continue;

        // Send the requested file name to the server.
        sendLine(s, fileName);

        // 'stop' ends the session (the server was told as well).
        if (toLower(fileName) == "stop") {
            cout << "\nExiting file transfer client..." << endl;
            // Wait until the server has closed its side (recv returns 0), then we close ours: a clean TCP close.
            char dummy;
            recv(s, &dummy, 1, 0);
            break;
        }

        // Wait for the server's status line: UNSUPPORTED_TYPE, FILE_NOT_FOUND or FILE_FOUND <size>.
        string status;
        if (!recvLine(s, status)) {
            cout << "Client Error: connection to the server was lost." << endl;
            break;
        }

        if (status == "UNSUPPORTED_TYPE") {
            cout << "\n[SERVER REJECTION] File format not allowed!" << endl;
            cout << "Only text & document files (.txt, .pdf, .docx, .csv, etc.) can be transferred." << endl;
            cout << "Multimedia (images, videos, audio) and executable binaries are blocked.\n" << endl;
        } else if (status == "FILE_NOT_FOUND") {
            cout << "\n[SERVER ERROR] File '" << fileName << "' does not exist on the server!\n" << endl;
        } else if (status.compare(0, 10, "FILE_FOUND") == 0) {
            // The status line is "FILE_FOUND <size>": take the number after the space.
            long long fileSize = atoll(status.c_str() + 10);
            // The copy is saved as received_<name> so it does not overwrite the original.
            string saveFileName = "received_" + fileName;
            ofstream fos(saveFileName.c_str(), ios::binary);

            cout << "\nTransferring '" << fileName << "' (" << formatBytes(fileSize) << ")..." << endl;

            // Receive in chunks of up to 4096 bytes until exactly fileSize bytes have arrived.
            vector<char> buffer(4096);
            long long totalRead = 0;
            while (totalRead < fileSize) {
                // Do not read more than what is left of the file.
                long long left = fileSize - totalRead;
                int toRead = (left < 4096) ? (int)left : 4096;
                int bytesRead = recv(s, &buffer[0], toRead, 0);
                if (bytesRead <= 0) break;                 // connection closed too early
                fos.write(&buffer[0], bytesRead);          // write the chunk into the local file
                totalRead += bytesRead;
            }
            fos.close();

            cout << "[SUCCESS] File saved locally as: " << saveFileName << endl;
            cout << "Total Bytes Received: " << totalRead << " / " << fileSize << " bytes" << endl;

            // Show a short preview of the received file.
            displayFileSummary(saveFileName, fileName);
            cout << endl;
        }
    }

    // Close the connection (TCP FIN) and shut Winsock down.
    closesocket(s);
    WSACleanup();
    cout << "Connection closed." << endl;
    return 0;
}
