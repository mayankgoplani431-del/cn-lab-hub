// Experiment 12a: TCP Socket Programming for Audio and Video File Transfer
//
// Problem Statement:
// To implement a client-server application using TCP sockets for transferring audio and video files between two
// systems.
// a. Audio File
// File: Sender.cpp
//
// BEGINNER NOTES:
// TCP AUDIO file transfer. This program is the SENDER (TCP client side). It asks for an audio file (e.g. sample_audio.wav)
// and sends it to the Receiver. It uses the Berkeley socket calls (Winsock on Windows):
//     socket() -> connect() -> send() -> closesocket()
// Protocol (what travels on the TCP connection, in this order):
//     1) file name  as one text line ending with a newline   e.g.  sample_audio.wav\n
//     2) file size  as one text line ending with a newline   e.g.  128078\n
//     3) the raw file bytes (exactly "size" bytes, sent in pieces of 4096 bytes)
// The file is opened in BINARY mode, so audio/video bytes are sent exactly as they are on disk.
// Run order: start the Receiver FIRST, then run this Sender in a second terminal and type the file name.
//
// HOW TO COMPILE / RUN (in the VS Code terminal, which is PowerShell, inside this folder):
//     g++ Sender.cpp -o Sender.exe -lws2_32
//     .\Sender.exe                    (Receiver on this same PC: 127.0.0.1)
//     .\Sender.exe 192.168.1.5        (Receiver on another PC: give ITS IP address)
// TCP port used by this experiment: 5012 (must be the same in Receiver.cpp).

#include <winsock2.h>   // Winsock: socket, connect, send, closesocket, WSAStartup
#include <ws2tcpip.h>   // extra Winsock helpers
#include <windows.h>    // GetFullPathNameA, GetFileAttributesA
#include <iostream>     // cin / cout
#include <fstream>      // ifstream: reading the file from disk
#include <string>       // string type
using namespace std;

// Receiver's port number (must match the Receiver). Printed in the banner of both programs.
const int PORT = 5012;

// send() may send fewer bytes than asked, so keep calling it until everything has gone out.
// Returns true on success, false on a network error.
bool sendAll(SOCKET s, const char *data, int length)
{
    int sent = 0;
    while (sent < length)
    {
        int n = send(s, data + sent, length - sent, 0);   // n = bytes accepted by TCP
        if (n == SOCKET_ERROR)
            return false;
        sent += n;
    }
    return true;
}

int main(int argc, char *argv[])
{
    // Receiver address. Default = this same PC (127.0.0.1). For two PCs give the other PC's IP as the
    // first command-line argument, e.g.  .\Sender.exe 192.168.1.5
    string serverAddress = "127.0.0.1";
    if (argc > 1)
        serverAddress = argv[1];

    // 1. Prompt user for the file
    cout << "Enter the Audio/Video file name or path to transfer: ";
    string filePath;
    getline(cin, filePath);

    // Verify the file exists and is not a folder.
    DWORD attr = GetFileAttributesA(filePath.c_str());
    if (filePath.empty() || attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY))
    {
        cout << "Error: File does not exist or is not a valid file." << endl;
        return 1;
    }

    // Open the file in BINARY mode (ios::binary) and jump to the end to learn its size.
    ifstream fileIn(filePath.c_str(), ios::binary);
    if (!fileIn)
    {
        cout << "Error: File does not exist or is not a valid file." << endl;
        return 1;
    }
    fileIn.seekg(0, ios::end);
    long long fileSize = fileIn.tellg();
    fileIn.seekg(0, ios::beg);

    // The file NAME without the folder part (text after the last \ or /).
    size_t slash = filePath.find_last_of("\\/");
    string fileName = (slash == string::npos) ? filePath : filePath.substr(slash + 1);

    // Full path, only for display.
    char fullPath[MAX_PATH];
    GetFullPathNameA(filePath.c_str(), MAX_PATH, fullPath, NULL);

    // Display details in terminal
    cout << "\n--- File Details ---" << endl;
    cout << "Name: " << fileName << endl;
    cout << "Path: " << fullPath << endl;
    cout << "Size: " << fileSize << " bytes" << endl;
    cout << "--------------------\n" << endl;

    // 2. Connect to receiver and send data
    // Start Winsock (needed once at the start of every Windows socket program).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Network Error: WSAStartup failed." << endl;
        return 1;
    }

    // socket(): create a TCP socket (AF_INET = IPv4, SOCK_STREAM = TCP).
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
    {
        cout << "Network Error: cannot create socket (error " << WSAGetLastError() << ")." << endl;
        WSACleanup();
        return 1;
    }

    // Fill in the Receiver's address: family, port (htons = host to network byte order) and IP.
    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr(serverAddress.c_str());
    if (server.sin_addr.s_addr == INADDR_NONE)          // not a dotted IP: try it as a host name ("localhost")
    {
        hostent *host = gethostbyname(serverAddress.c_str());
        if (host == NULL)
        {
            cout << "Network Error: unknown host " << serverAddress << endl;
            closesocket(sock);
            WSACleanup();
            return 1;
        }
        server.sin_addr.s_addr = *(unsigned long *)host->h_addr_list[0];
    }

    // connect(): TCP 3-way handshake with the Receiver.
    if (connect(sock, (sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        int err = WSAGetLastError();
        if (err == WSAECONNREFUSED)
            cout << "Network Error: Connection refused (is the Receiver running on "
                 << serverAddress << ":" << PORT << "?)" << endl;
        else
            cout << "Network Error: connect failed (error " << err << ")" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // Connection is established.
    cout << "Connected to receiver. Initiating transfer..." << endl;

    // Send the file metadata (name and size) first, each as one text line.
    string nameLine = fileName + "\n";                       // protocol step 1: the file NAME
    string sizeLine = to_string(fileSize) + "\n";            // protocol step 2: the file SIZE in bytes
    if (!sendAll(sock, nameLine.c_str(), (int)nameLine.length()) ||
        !sendAll(sock, sizeLine.c_str(), (int)sizeLine.length()))
    {
        cout << "Network Error: send failed (error " << WSAGetLastError() << ")" << endl;
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // Send the actual media file bytes: protocol step 3, in chunks of 4096 bytes.
    char buffer[4096];
    long long totalSent = 0;
    while (fileIn.read(buffer, sizeof(buffer)) || fileIn.gcount() > 0)
    {
        int bytesRead = (int)fileIn.gcount();                // how many bytes the last read() really got
        if (!sendAll(sock, buffer, bytesRead))
        {
            cout << "Network Error: send failed (error " << WSAGetLastError() << ")" << endl;
            closesocket(sock);
            WSACleanup();
            return 1;
        }
        totalSent += bytesRead;
    }

    // Whole file has been sent.
    cout << "Transfer complete! Total bytes sent: " << totalSent << endl;

    // Close the file and the TCP connection (this sends the FIN), then stop Winsock.
    fileIn.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
