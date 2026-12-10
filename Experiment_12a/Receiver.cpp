// Experiment 12a: TCP Socket Programming for Audio and Video File Transfer
//
// Problem Statement:
// To implement a client-server application using TCP sockets for transferring audio and video files between two
// systems.
// a. Audio File
// File: Receiver.cpp
//
// BEGINNER NOTES:
// TCP AUDIO file transfer. This program is the RECEIVER (TCP server side). It waits, then receives an audio file and
// saves it as received_<name>. It uses the Berkeley socket calls (Winsock on Windows):
//     socket() -> bind() -> listen() -> accept() -> recv() -> closesocket()
// Protocol (what the Sender puts on the TCP connection, in this order):
//     1) file name  as one text line ending with a newline   e.g.  sample_audio.wav\n
//     2) file size  as one text line ending with a newline   e.g.  128078\n
//     3) the raw file bytes (exactly "size" bytes)
// The output file is opened in BINARY mode (ios::binary), so the saved copy is identical to the original.
// Run order: start the Receiver FIRST (it waits on port 5012), then run the Sender in a second terminal.
//
// HOW TO COMPILE / RUN (in the VS Code terminal, which is PowerShell, inside this folder):
//     g++ Receiver.cpp -o Receiver.exe -lws2_32
//     .\Receiver.exe
// TCP port used by this experiment: 5012 (must be the same in Sender.cpp).

#include <winsock2.h>   // Winsock: socket, bind, listen, accept, recv, closesocket, WSAStartup
#include <ws2tcpip.h>   // extra Winsock helpers
#include <iostream>     // cout
#include <fstream>      // ofstream: writing the file to disk
#include <string>       // string type
#include <cctype>       // tolower
using namespace std;

// Port to listen on. The Sender must use the same port.
const int PORT = 5012;

// Reads one text line (up to the newline) from the socket, one byte at a time.
// Returns false if the connection closed or failed before a full line arrived.
bool recvLine(SOCKET s, string &line)
{
    line = "";
    char c;
    while (true)
    {
        int n = recv(s, &c, 1, 0);       // n = 1 byte read, 0 = peer closed, SOCKET_ERROR = error
        if (n <= 0)
            return false;
        if (c == '\n')
            return true;
        if (c != '\r')
            line += c;
    }
}

// Does 'text' end with 'ending'? (used for the extension check)
bool endsWith(const string &text, const string &ending)
{
    return text.length() >= ending.length() &&
           text.compare(text.length() - ending.length(), ending.length(), ending) == 0;
}

int main()
{
    // Start Winsock (needed once at the start of every Windows socket program).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Receiver Error: WSAStartup failed." << endl;
        return 1;
    }

    // socket(): create the TCP server socket (AF_INET = IPv4, SOCK_STREAM = TCP).
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Receiver Error: cannot create socket (error " << WSAGetLastError() << ")." << endl;
        WSACleanup();
        return 1;
    }

    // Port reuse: on Windows a port is free again as soon as the program has ended, so the Receiver can be
    // started again at once. (We do NOT set SO_REUSEADDR here: on Windows it would let a second Receiver
    // bind to the same port, and the 'port already in use' error below would never appear.)

    // bind(): attach the socket to our port on ALL addresses of this PC (loopback, Wi-Fi, Ethernet).
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);              // htons = host to network byte order
    if (bind(serverSocket, (sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR)
    {
        cout << "Receiver Error: bind failed (error " << WSAGetLastError()
             << "). Port " << PORT << " is probably already in use." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // listen(): the socket now waits for incoming connections (queue of up to 1 waiting client).
    listen(serverSocket, 1);
    cout << "Receiver is listening on port " << PORT << "..." << endl;

    // Wait for sender to connect.
    // accept() BLOCKS until the sender connects (TCP 3-way handshake) and returns a NEW socket for that connection.
    SOCKET sock = accept(serverSocket, NULL, NULL);
    if (sock == INVALID_SOCKET)
    {
        cout << "Receiver Error: accept failed (error " << WSAGetLastError() << ")." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Sender connected." << endl;

    // 1. Read the file metadata (name and size), one text line each.
    string fileName, sizeText;
    if (!recvLine(sock, fileName) || !recvLine(sock, sizeText))
    {
        cout << "Receiver Error: connection closed before the file name and size arrived." << endl;
        closesocket(sock);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }
    long long fileSize = atoll(sizeText.c_str());   // text "128078" -> number 128078

    // Convert to lowercase for reliable extension checking.
    string lowerCaseName = fileName;
    for (size_t i = 0; i < lowerCaseName.length(); i++)
        lowerCaseName[i] = (char)tolower((unsigned char)lowerCaseName[i]);

    // Validate if the file is an allowed Audio or Video format.
    bool isAudio = endsWith(lowerCaseName, ".mp3") || endsWith(lowerCaseName, ".wav") ||
                   endsWith(lowerCaseName, ".aac");
    bool isVideo = endsWith(lowerCaseName, ".mp4") || endsWith(lowerCaseName, ".mkv") ||
                   endsWith(lowerCaseName, ".avi") || endsWith(lowerCaseName, ".mov");

    // Neither audio nor video: refuse the transfer, close everything and stop.
    if (!isAudio && !isVideo)
    {
        cout << "Transfer rejected. Only Audio (.mp3, .wav, .aac) or Video (.mp4, .mkv, .avi, .mov) files are allowed." << endl;
        cout << "Attempted file: " << fileName << endl;
        closesocket(sock);
        closesocket(serverSocket);
        WSACleanup();
        return 0;
    }

    // Show details about the file that is arriving.
    cout << "\n--- Incoming Transfer ---" << endl;
    cout << "File Name: " << fileName << endl;
    cout << "File Type: " << (isAudio ? "Audio File" : "Video File") << endl;
    cout << "File Size: " << fileSize << " bytes" << endl;
    cout << "-------------------------\n" << endl;

    // Local name for the copy: 'received_' + original name, so the original is not overwritten when testing on one PC.
    string saveAs = "received_" + fileName;

    // 2. Read the file bytes and save to disk (BINARY mode).
    ofstream fileOut(saveAs.c_str(), ios::binary);
    char buffer[4096];                 // a buffer is a small temporary byte array
    long long totalReceived = 0;

    cout << "Receiving media data..." << endl;

    // Read only up to the expected file size.
    // Step 2: read chunks from the socket until exactly fileSize bytes have arrived (never read past the file).
    while (totalReceived < fileSize)
    {
        long long remaining = fileSize - totalReceived;
        int want = (remaining < (long long)sizeof(buffer)) ? (int)remaining : (int)sizeof(buffer);
        int bytesRead = recv(sock, buffer, want, 0);
        if (bytesRead <= 0)            // 0 = sender closed early, negative = error
            break;
        fileOut.write(buffer, bytesRead);     // write the chunk just read into the file
        totalReceived += bytesRead;
    }

    if (totalReceived < fileSize)
        cout << "Receiver Error: connection lost after " << totalReceived << " of " << fileSize << " bytes." << endl;
    else
        cout << "Transfer complete! File saved as: " << saveAs << endl;

    // Close resources: the file and the TCP connection (FIN packets are exchanged), then stop Winsock.
    fileOut.close();
    closesocket(sock);
    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
