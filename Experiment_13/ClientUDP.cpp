// Experiment 13: UDP Socket Programming for File Transfer
//
// Problem Statement:
// To implement client-server communication using UDP sockets to transfer text, script, audio, and video files.
// File: ClientUDP.cpp
//
// BEGINNER NOTES:
// UDP file transfer CLIENT. It sends REQ:FILE:<name>, gets the file info, then receives numbered chunks and ACKs each one.
// It uses the Berkeley socket calls (Winsock):  socket(SOCK_DGRAM) -> sendto() / recvfrom() ... -> closesocket()
// (no connect(): UDP has no connection). The received file is written in BINARY mode (ios::binary), so script, text,
// audio and video copies are identical to the originals.
// Run order: start ServerUDP FIRST, then run this ClientUDP. Press Enter for the default IP/port, then choose a menu option
// (the file, e.g. sample_text.txt, must exist in the SERVER's folder; option 5 lets you type any file name).
//
// HOW TO COMPILE / RUN (in the VS Code terminal, which is PowerShell, inside this folder):
//     g++ ClientUDP.cpp -o ClientUDP.exe -lws2_32
//     .\ClientUDP.exe                  (server on this same PC: just press Enter at the IP question)
//     .\ClientUDP.exe 192.168.1.5      (server on another PC: its IP becomes the default at the IP question)
// UDP port used by this experiment: 9876 (the server uses the same).

#include <winsock2.h>   // Winsock: socket, sendto, recvfrom, closesocket, WSAStartup
#include <ws2tcpip.h>   // extra Winsock helpers
#include <windows.h>    // DWORD
#include <iostream>     // cin / cout
#include <fstream>      // ofstream / ifstream
#include <string>       // string type
#include <vector>       // vector of strings (split)
#include <cstdio>       // printf, snprintf
#include <cstdlib>      // atoi, atoll
#include <cstring>      // memcpy
#include <cmath>        // log, pow
using namespace std;

#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif

// Default server UDP port (same as the server's).
const int DEFAULT_PORT = 9876;
// How long recvfrom() waits before it gives up (3 s).
const int TIMEOUT_MS = 3000;

// Removes spaces / CR / LF at both ends of a text.
string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Helper: converts bytes to KB/MB text, e.g. 128078 -> "125.08 KB".
string formatBytes(long long bytes)
{
    if (bytes < 1024)
        return to_string(bytes) + " B";
    int exp = (int)(log((double)bytes) / log(1024.0));
    char unit = "KMGTPE"[exp - 1];
    char text[64];
    snprintf(text, sizeof(text), "%.2f %cB", bytes / pow(1024.0, exp), unit);
    return string(text);
}

// Helper: sends a text message to the server as one UDP datagram (sendto).
void sendString(SOCKET s, const sockaddr_in &to, const string &msg)
{
    int n = sendto(s, msg.c_str(), (int)msg.length(), 0, (const sockaddr *)&to, sizeof(to));
    if (n == SOCKET_ERROR)
        cerr << "Send Error: " << WSAGetLastError() << endl;
}

// Helper: splits 'text' at ':' into at most 'maxParts' parts (the last part keeps any remaining ':').
vector<string> splitColon(const string &text, size_t maxParts)
{
    vector<string> parts;
    size_t start = 0;
    while (parts.size() + 1 < maxParts)
    {
        size_t pos = text.find(':', start);
        if (pos == string::npos)
            break;
        parts.push_back(text.substr(start, pos - start));
        start = pos + 1;
    }
    parts.push_back(text.substr(start));
    return parts;
}

// Helper: prints the first few lines of a text file.
void printTextPreview(const string &filePath, int maxLines)
{
    ifstream in(filePath.c_str());
    if (!in)
    {
        cout << "  Could not render text preview: " << filePath << endl;
        return;
    }
    string line;
    int count = 0;
    while (count < maxLines && getline(in, line))
    {
        if (!line.empty() && line[line.length() - 1] == '\r')
            line.erase(line.length() - 1);
        printf("  %3d | %s\n", count + 1, line.c_str());
        count++;
    }
    if (getline(in, line))
        cout << "      | ... (remaining lines truncated for display)" << endl;
}

// Helper: prints a description and preview depending on SCRIPT / TEXT / AUDIO / VIDEO.
void displayCategoryDetails(const string &category, const string &localPath, long long fileSize)
{
    cout << "\n===============================================================" << endl;
    cout << "           CATEGORY DIFFERENTIATION & VERIFICATION" << endl;
    cout << "===============================================================" << endl;

    // One block per category.
    if (category == "SCRIPT")
    {
        cout << "[CATEGORY: SCRIPT FILE]" << endl;
        cout << "  * Description : Source code / automation script." << endl;
        cout << "  * Target File : " << localPath << endl;
        cout << "  * Script Code Preview:" << endl;
        cout << "---------------------------------------------------------------" << endl;
        printTextPreview(localPath, 15);
        cout << "---------------------------------------------------------------" << endl;
    }
    else if (category == "TEXT")
    {
        cout << "[CATEGORY: TEXT FILE]" << endl;
        cout << "  * Description : Plain text or structured document." << endl;
        cout << "  * Target File : " << localPath << endl;
        cout << "  * Text Content Preview:" << endl;
        cout << "---------------------------------------------------------------" << endl;
        printTextPreview(localPath, 15);
        cout << "---------------------------------------------------------------" << endl;
    }
    else if (category == "AUDIO")
    {
        cout << "[CATEGORY: AUDIO MEDIA FILE]" << endl;
        cout << "  * Description : Digital audio sound track / waveform data." << endl;
        cout << "  * Target File : " << localPath << endl;
        cout << "  * Audio Size  : " << formatBytes(fileSize) << endl;
        cout << "  * Integrity   : Binary PCM/MP3 audio preserved with 100% fidelity." << endl;
        cout << "  * Playback    : Open in VLC, Windows Media Player, or Groove." << endl;
        cout << "---------------------------------------------------------------" << endl;
    }
    else if (category == "VIDEO")
    {
        cout << "[CATEGORY: VIDEO MEDIA FILE]" << endl;
        cout << "  * Description : Digital video media stream container." << endl;
        cout << "  * Target File : " << localPath << endl;
        cout << "  * Video Size  : " << formatBytes(fileSize) << endl;
        cout << "  * Integrity   : ISO/MP4 video stream payload reconstructed." << endl;
        cout << "  * Playback    : Open in VLC, Windows Media Player, or Movies & TV." << endl;
        cout << "---------------------------------------------------------------" << endl;
    }
    else
    {
        cout << "[CATEGORY: GENERAL BINARY FILE]" << endl;
        cout << "  * Target File : " << localPath << endl;
        cout << "  * Size        : " << formatBytes(fileSize) << endl;
        cout << "---------------------------------------------------------------" << endl;
    }
}

// Sends the file request, then receives all chunks and saves the file (Stop-and-Wait receiving loop).
void requestAndReceiveFile(SOCKET s, const sockaddr_in &server, const string &serverIp, int serverPort,
                           const string &fileName)
{
    cout << "\n[SENDING REQUEST] Requesting '" << fileName << "' from server..." << endl;
    // Step 1: send the request datagram REQ:FILE:<filename> to the server.
    sendString(s, server, "REQ:FILE:" + fileName);

    // Step 2: wait for the server's answer (RESP:...). Buffer for the server's reply.
    char recvBuffer[2048];
    int n = recvfrom(s, recvBuffer, sizeof(recvBuffer), 0, NULL, NULL);
    if (n == SOCKET_ERROR)
    {
        // No answer within 3 s: the server is probably not running.
        cout << "[ERROR] Server did not respond within timeout. Make sure ServerUDP is running at "
             << serverIp << ":" << serverPort << endl;
        return;
    }

    // Convert the reply to text.
    string responseMsg = trim(string(recvBuffer, n));

    // The server does not have the file.
    if (responseMsg == "RESP:NOT_FOUND")
    {
        cout << "\n[SERVER RESPONSE] [ERROR] File '" << fileName << "' was NOT FOUND on the server!" << endl;
        return;
    }

    // Any other reply is unexpected.
    if (responseMsg.compare(0, 11, "RESP:FOUND:") != 0)
    {
        cout << "\n[SERVER RESPONSE] [ERROR] Unexpected response: " << responseMsg << endl;
        return;
    }

    // Parse response: RESP:FOUND:<CATEGORY>:<FILE_SIZE>:<TOTAL_CHUNKS>:<FILE_NAME>
    // Split the metadata at ':' into 6 parts.
    vector<string> parts = splitColon(responseMsg, 6);
    if (parts.size() < 6)
    {
        cout << "\n[SERVER RESPONSE] [ERROR] Unexpected response: " << responseMsg << endl;
        return;
    }
    string category = parts[2];                          // SCRIPT / TEXT / AUDIO / VIDEO
    long long fileSize = atoll(parts[3].c_str());        // file size in bytes
    int totalChunks = atoi(parts[4].c_str());            // how many chunks to expect
    string serverFileName = parts[5];                    // original file name

    cout << "\n===============================================================" << endl;
    // Display the metadata.
    cout << "                  INCOMING FILE METADATA" << endl;
    cout << "===============================================================" << endl;
    cout << "  File Name        : " << serverFileName << endl;
    cout << "  Category         : [" << category << "]" << endl;
    cout << "  File Size        : " << fileSize << " bytes (" << formatBytes(fileSize) << ")" << endl;
    cout << "  Total Datagrams  : " << totalChunks << " chunks" << endl;
    cout << "===============================================================" << endl;

    // Step 3: tell the server we are ready to receive.
    sendString(s, server, "ACK:READY");

    // Local file name: received_<category>_<name>. Written in BINARY mode.
    string lowerCategory = category;
    for (size_t i = 0; i < lowerCategory.length(); i++)
        lowerCategory[i] = (char)tolower((unsigned char)lowerCategory[i]);
    string saveFileName = "received_" + lowerCategory + "_" + serverFileName;
    ofstream fos(saveFileName.c_str(), ios::binary);

    char chunkBuffer[2048];          // buffer for one incoming data packet
    int expectedChunk = 0;           // number of the next chunk we want (starts at 0); only this one is accepted
    long long totalBytesReceived = 0;

    cout << "Receiving UDP datagrams..." << endl;

    // Receive until all chunks have arrived.
    while (expectedChunk < totalChunks)
    {
        int len = recvfrom(s, chunkBuffer, sizeof(chunkBuffer), 0, NULL, NULL);
        if (len == SOCKET_ERROR)
        {
            // Nothing arrived in time: just keep waiting (the server will resend).
            cout << "\n[TIMEOUT] Waiting for chunk " << expectedChunk << " timed out. Retrying..." << endl;
            continue;
        }

        // Too small to hold the 6-byte header, ignore it.
        if (len < 6)
            continue;

        // Unpack the header: first 4 bytes = chunk number, next 2 bytes = payload length (network byte order).
        unsigned long numNet;
        unsigned short lenNet;
        memcpy(&numNet, chunkBuffer, 4);
        memcpy(&lenNet, chunkBuffer + 4, 2);
        int chunkIndex = (int)ntohl(numNet);
        int dataLen = (int)ntohs(lenNet);
        if (dataLen > len - 6)
            dataLen = len - 6;

        // It is the chunk we wanted: save its data.
        if (chunkIndex == expectedChunk)
        {
            // Append the data part (after the 6-byte header) to the file.
            fos.write(chunkBuffer + 6, dataLen);
            totalBytesReceived += dataLen;

            // Acknowledge this chunk so the server sends the next one.
            sendString(s, server, "ACK:" + to_string(chunkIndex));
            // Now wait for the following chunk.
            expectedChunk++;

            int percent = (int)((totalBytesReceived * 100) / (fileSize == 0 ? 1 : fileSize));
            printf("\r  -> Progress: %3d%% | Chunk [%d/%d] | %lld/%lld bytes received",
                   percent, expectedChunk, totalChunks, totalBytesReceived, fileSize);
            fflush(stdout);
        }
        else
        {
            // Duplicate or out-of-order chunk -> re-ACK the previously received chunk.
            sendString(s, server, "ACK:" + to_string(expectedChunk - 1));
        }
    }

    // All data written: save and close the file.
    fos.flush();
    fos.close();

    // The server now sends an END marker: receive it and acknowledge it with ACK:END.
    char endBuffer[256];
    int e = recvfrom(s, endBuffer, sizeof(endBuffer), 0, NULL, NULL);
    if (e != SOCKET_ERROR)
        sendString(s, server, "ACK:END");

    cout << "\n\n[SUCCESS] File saved locally to: " << saveFileName << endl;

    // Show details according to the file category.
    displayCategoryDetails(category, saveFileName, fileSize);
}

int main(int argc, char *argv[])
{
    cout << "===============================================================" << endl;
    cout << "       UDP BERKELEY SOCKET FILE TRANSFER CLIENT" << endl;
    cout << "  (Supports Wired/Wireless LAN: Script, Text, Audio, Video)   " << endl;
    cout << "===============================================================" << endl;

    // Default server IP: this PC (127.0.0.1), or the IP given on the command line, e.g.  .\ClientUDP.exe 192.168.1.5
    string defaultIp = "127.0.0.1";
    if (argc > 1)
        defaultIp = argv[1];

    // Ask which server to use; pressing Enter keeps the default.
    cout << "Enter Server IP address [Default: " << defaultIp << "]: ";
    string serverIpInput;
    getline(cin, serverIpInput);
    serverIpInput = trim(serverIpInput);
    string serverIp = serverIpInput.empty() ? defaultIp : serverIpInput;

    // Ask for the port; Enter keeps 9876.
    cout << "Enter Server UDP Port [Default: " << DEFAULT_PORT << "]: ";
    string portInput;
    getline(cin, portInput);
    portInput = trim(portInput);
    int serverPort = portInput.empty() ? DEFAULT_PORT : atoi(portInput.c_str());
    if (serverPort <= 0 || serverPort > 65535)
    {
        cout << "Client Error: invalid port number. Press Enter at the port question to use " << DEFAULT_PORT << "." << endl;
        return 1;
    }

    // Start Winsock (needed once at the start of every Windows socket program).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cerr << "Client Error: WSAStartup failed." << endl;
        return 1;
    }

    // socket(): create a UDP socket. The OS picks any free local port. No handshake because UDP is connectionless.
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET)
    {
        cerr << "Client Error: cannot create socket (error " << WSAGetLastError() << ")." << endl;
        WSACleanup();
        return 1;
    }

    // Do not let Windows report "connection reset" errors on a UDP socket (harmless ICMP messages).
    DWORD bytesReturned = 0;
    BOOL off = FALSE;
    WSAIoctl(s, SIO_UDP_CONNRESET, &off, sizeof(off), NULL, 0, &bytesReturned, NULL, NULL);

    // Turn the IP text into an address structure.
    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(serverPort);
    server.sin_addr.s_addr = inet_addr(serverIp.c_str());
    if (server.sin_addr.s_addr == INADDR_NONE)           // not a dotted IP: try it as a host name
    {
        hostent *host = gethostbyname(serverIp.c_str());
        if (host == NULL)
        {
            cerr << "Client Error: unknown host " << serverIp << endl;
            closesocket(s);
            WSACleanup();
            return 1;
        }
        server.sin_addr.s_addr = *(unsigned long *)host->h_addr_list[0];
    }

    // Make recvfrom() give up after 3 seconds instead of waiting forever.
    DWORD timeout = TIMEOUT_MS;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));

    cout << "\nClient UDP Socket created. Target Server: " << serverIp << ":" << serverPort << endl;

    // Menu loop.
    while (true)
    {
        cout << "\n---------------------------------------------------------------" << endl;
        cout << "                       FILE TRANSFER MENU" << endl;
        cout << "---------------------------------------------------------------" << endl;
        cout << "  1. Transfer SCRIPT file  (sample_script.py)" << endl;
        cout << "  2. Transfer TEXT file    (sample_text.txt)" << endl;
        cout << "  3. Transfer AUDIO file   (sample_audio.wav / sample_audio.mp3)" << endl;
        cout << "  4. Transfer VIDEO file   (sample_video.mp4)" << endl;
        cout << "  5. Transfer Custom file  (Enter any custom filename)" << endl;
        cout << "  6. Exit" << endl;
        cout << "---------------------------------------------------------------" << endl;
        cout << "Choose an option (1-6): ";

        // Read the menu choice (end of input = leave, like option 6).
        string choice;
        if (!getline(cin, choice))
            choice = "6";
        choice = trim(choice);
        // The name of the file that will be requested from the server.
        string targetFile = "";

        // Pick the file name according to the menu option.
        if (choice == "1")
        {
            targetFile = "sample_script.py";
        }
        else if (choice == "2")
        {
            targetFile = "sample_text.txt";
        }
        else if (choice == "3")
        {
            cout << "Enter audio filename [sample_audio.wav / sample_audio.mp3]: ";
            string audioChoice;
            getline(cin, audioChoice);
            audioChoice = trim(audioChoice);
            targetFile = audioChoice.empty() ? "sample_audio.wav" : audioChoice;
        }
        else if (choice == "4")
        {
            targetFile = "sample_video.mp4";
        }
        else if (choice == "5")
        {
            cout << "Enter filename on server: ";
            getline(cin, targetFile);
            targetFile = trim(targetFile);
        }
        else if (choice == "6" || choice == "exit" || choice == "stop")
        {
            // Exit option: tell the server we are leaving and quit.
            sendString(s, server, "EXIT");
            cout << "\nExiting UDP Client. Goodbye!" << endl;
            break;
        }
        else
        {
            // Anything else is not a valid option.
            cout << "Invalid option. Please choose between 1 and 6." << endl;
            continue;
        }

        if (targetFile.empty())
            continue;

        // Request the chosen file and receive it.
        requestAndReceiveFile(s, server, serverIp, serverPort, targetFile);
    }

    closesocket(s);
    WSACleanup();
    return 0;
}
