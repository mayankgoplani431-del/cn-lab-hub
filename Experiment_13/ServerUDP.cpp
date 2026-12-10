// Experiment 13: UDP Socket Programming for File Transfer
//
// Problem Statement:
// To implement client-server communication using UDP sockets to transfer text, script, audio, and video files.
// File: ServerUDP.cpp
//
// BEGINNER NOTES:
// UDP file transfer SERVER. UDP = no connection, no guaranteed delivery, no ordering, so the program itself
// adds ACKs, chunk numbers and retransmission (Stop-and-Wait). It uses the Berkeley socket calls (Winsock):
//     socket(SOCK_DGRAM) -> bind() -> recvfrom() / sendto() ... -> closesocket()
// (there is NO listen(), accept() or connect() in UDP).
// Packet format of a data datagram: [4 bytes chunk number][2 bytes length][data]   (numbers in network byte order).
// Messages: REQ:FILE:<name> (client) -> RESP:FOUND:... (server) -> ACK:READY -> data chunks / ACK:<n> -> END:... / ACK:END.
// Files are read in BINARY mode (ios::binary), so script, text, audio and video are all sent byte for byte.
// Run order: 1) the files (e.g. sample_text.txt) must be in the folder you start the server from  2) start ServerUDP FIRST
// 3) start ClientUDP in a second terminal (press Enter twice for default IP 127.0.0.1 and port 9876).
//
// HOW TO COMPILE / RUN (in the VS Code terminal, which is PowerShell, inside this folder):
//     g++ ServerUDP.cpp -o ServerUDP.exe -lws2_32
//     .\ServerUDP.exe
// UDP port used by this experiment: 9876 (the client uses the same). Stop the server with Ctrl+C.

#include <winsock2.h>   // Winsock: socket, bind, sendto, recvfrom, closesocket, WSAStartup
#include <ws2tcpip.h>   // extra Winsock helpers
#include <windows.h>    // GetFileAttributesA
#include <iostream>     // cout / cerr
#include <fstream>      // ifstream: reading the file from disk
#include <string>       // string type
#include <cstdio>       // printf, snprintf
#include <cstring>      // memcpy
#include <cmath>        // log, pow
using namespace std;

#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif

// UDP port the server listens on. The client must send to this port.
const int PORT = 9876;
// The file is cut into pieces of 1024 bytes; each piece travels in one UDP packet (datagram).
const int CHUNK_SIZE = 1024;      // 1 KB payload per UDP packet
// How long to wait for an ACK before sending the same chunk again.
const int TIMEOUT_MS = 1500;      // 1.5 s timeout for ACK retransmission
// Give up on a chunk after this many failed attempts.
const int MAX_RETRIES = 5;

// Removes spaces / CR / LF at both ends of a text.
string trim(const string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos)
        return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Does 'text' end with 'ending'?
bool endsWith(const string &text, const string &ending)
{
    return text.length() >= ending.length() &&
           text.compare(text.length() - ending.length(), ending.length(), ending) == 0;
}

// Helper: decides SCRIPT / TEXT / AUDIO / VIDEO / OTHER from the file extension.
string getFileCategory(const string &fileName)
{
    // Lower-case so extensions match in any case.
    string lower = trim(fileName);
    for (size_t i = 0; i < lower.length(); i++)
        lower[i] = (char)tolower((unsigned char)lower[i]);

    const char *scripts[] = {".py", ".sh", ".js", ".bat", ".rb", ".pl", ".php", ".ps1", ".cmd"};
    const char *texts[]   = {".txt", ".csv", ".md", ".log", ".json", ".xml", ".html", ".htm", ".rtf", ".tsv", ".pdf", ".docx"};
    const char *audios[]  = {".wav", ".mp3", ".aac", ".flac", ".ogg", ".m4a", ".wma"};
    const char *videos[]  = {".mp4", ".mkv", ".avi", ".mov", ".wmv", ".flv", ".webm", ".3gp", ".m4v"};

    for (size_t i = 0; i < sizeof(scripts) / sizeof(scripts[0]); i++) if (endsWith(lower, scripts[i])) return "SCRIPT";
    for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++)     if (endsWith(lower, texts[i]))   return "TEXT";
    for (size_t i = 0; i < sizeof(audios) / sizeof(audios[0]); i++)   if (endsWith(lower, audios[i]))  return "AUDIO";
    for (size_t i = 0; i < sizeof(videos) / sizeof(videos[0]); i++)   if (endsWith(lower, videos[i]))  return "VIDEO";
    return "OTHER";
}

// Helper: converts a byte count into KB / MB text, e.g. 128078 -> "125.08 KB".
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

// Helper: sends a text message to the given address as one UDP datagram (sendto).
void sendString(SOCKET s, const sockaddr_in &to, const string &msg)
{
    int n = sendto(s, msg.c_str(), (int)msg.length(), 0, (const sockaddr *)&to, sizeof(to));
    if (n == SOCKET_ERROR)
        cerr << "Send Error: " << WSAGetLastError() << endl;
}

// Helper: waits up to timeoutMs for a datagram whose text equals expectedAck.
// Returns true if it arrived, false on timeout. Other messages are ignored.
bool waitForAck(SOCKET s, const string &expectedAck, int timeoutMs)
{
    char buffer[256];
    // SO_RCVTIMEO makes recvfrom() give up after timeoutMs milliseconds.
    DWORD timeout = timeoutMs;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));
    bool result = false;
    while (true)
    {
        sockaddr_in from;
        int fromLen = sizeof(from);
        int n = recvfrom(s, buffer, sizeof(buffer), 0, (sockaddr *)&from, &fromLen);
        if (n == SOCKET_ERROR)
        {
            if (WSAGetLastError() == WSAECONNRESET)
                continue;                     // ignore stray ICMP errors
            break;                            // timeout (or error): the ACK did not come
        }
        string msg = trim(string(buffer, n));
        if (msg == expectedAck)               // it is the ACK we wanted: success
        {
            result = true;
            break;
        }
    }
    timeout = 0;                              // reset to "wait forever"
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));
    return result;
}

// Looks for the file and sends it, one chunk at a time, waiting for an ACK for each chunk (Stop-and-Wait).
void handleFileTransfer(SOCKET s, const sockaddr_in &client, const string &fileName)
{
    // Is the requested file in the server's current folder?
    DWORD attr = GetFileAttributesA(fileName.c_str());
    if (fileName.empty() || attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY))
    {
        cout << "[ERROR] File '" << fileName << "' not found on server." << endl;
        sendString(s, client, "RESP:NOT_FOUND");
        return;
    }

    // Open in BINARY mode; seek to the end to get the size.
    ifstream fis(fileName.c_str(), ios::binary);
    if (!fis)
    {
        cout << "[ERROR] File '" << fileName << "' not found on server." << endl;
        sendString(s, client, "RESP:NOT_FOUND");
        return;
    }
    fis.seekg(0, ios::end);
    long long fileSize = fis.tellg();
    fis.seekg(0, ios::beg);

    // The file name without any folder part.
    size_t slash = fileName.find_last_of("\\/");
    string baseName = (slash == string::npos) ? fileName : fileName.substr(slash + 1);

    // Work out the file type (SCRIPT, TEXT, AUDIO or VIDEO) from its extension.
    string category = getFileCategory(fileName);
    // How many 1024-byte chunks are needed (rounded up).
    int totalChunks = (int)((fileSize + CHUNK_SIZE - 1) / CHUNK_SIZE);
    if (totalChunks == 0)
        totalChunks = 1;

    cout << "---------------------------------------------------------------" << endl;
    cout << "File Identified      : " << fileName << endl;
    cout << "File Category        : [" << category << "]" << endl;
    cout << "File Size            : " << fileSize << " bytes (" << formatBytes(fileSize) << ")" << endl;
    cout << "Total UDP Chunks     : " << totalChunks << " chunks (" << CHUNK_SIZE << "bytes/chunk)" << endl;
    cout << "---------------------------------------------------------------" << endl;

    // Metadata message so the client knows what is coming: RESP:FOUND:<category>:<size>:<chunks>:<name>.
    string metaResponse = "RESP:FOUND:" + category + ":" + to_string(fileSize) + ":" +
                          to_string(totalChunks) + ":" + baseName;
    sendString(s, client, metaResponse);

    // Wait up to 3 s for the client to answer ACK:READY. If it never does, cancel.
    if (!waitForAck(s, "ACK:READY", 3000))
    {
        cout << "[ABORTED] Client did not respond with ACK:READY. Cancelling transfer.\n" << endl;
        return;
    }

    cout << "Client ready. Starting reliable datagram stream..." << endl;

    char fileBuffer[CHUNK_SIZE];            // holds one chunk read from disk
    char packet[6 + CHUNK_SIZE];            // header (6 bytes) + data
    int chunkIndex = 0;
    long long totalBytesSent = 0;

    // Read the next chunk from the file until the end of the file.
    while (fis.read(fileBuffer, CHUNK_SIZE) || fis.gcount() > 0)
    {
        int bytesRead = (int)fis.gcount();

        // Build the packet: a 6-byte header (4 bytes chunk number + 2 bytes data length) followed by the data.
        unsigned long num = htonl((unsigned long)chunkIndex);        // chunk number, network byte order
        unsigned short len = htons((unsigned short)bytesRead);       // data length, network byte order
        memcpy(packet, &num, 4);
        memcpy(packet + 4, &len, 2);
        memcpy(packet + 6, fileBuffer, bytesRead);
        int packetLength = 6 + bytesRead;

        // Stop-and-Wait: send the chunk and wait for ACK:<chunkNumber>. If no ACK arrives, send it again.
        bool ackReceived = false;
        int retries = 0;
        while (!ackReceived && retries < MAX_RETRIES)
        {
            // SEND the UDP datagram to the client's IP and port.
            sendto(s, packet, packetLength, 0, (const sockaddr *)&client, sizeof(client));
            string expectedAck = "ACK:" + to_string(chunkIndex);
            ackReceived = waitForAck(s, expectedAck, TIMEOUT_MS);

            // No ACK in time: count a retry and the loop sends the same chunk again.
            if (!ackReceived)
            {
                retries++;
                cout << "  [TIMEOUT] Retrying chunk " << chunkIndex << " (Attempt " << (retries + 1)
                     << "/" << MAX_RETRIES << ")..." << endl;
            }
        }

        if (!ackReceived)
        {
            cerr << "[FAILED] Maximum retries exceeded for chunk " << chunkIndex << ". Aborting transfer." << endl;
            return;
        }

        // Chunk was acknowledged: update the counters.
        totalBytesSent += bytesRead;
        chunkIndex++;

        // Progress display.
        int percent = (int)((totalBytesSent * 100) / fileSize);
        printf("\r  -> Progress: %3d%% | Chunk [%d/%d] | %lld/%lld bytes sent",
               percent, chunkIndex, totalChunks, totalBytesSent, fileSize);
        fflush(stdout);
    }

    cout << "\nAll " << totalChunks << " chunks sent successfully. Sending END marker..." << endl;

    // After the last chunk send an END marker so the client knows the file is complete.
    string endMsg = "END:" + category + ":" + baseName + ":" + to_string(totalChunks);
    // Send END until the client answers ACK:END (or retries run out).
    bool endAck = false;
    int endRetries = 0;
    while (!endAck && endRetries < MAX_RETRIES)
    {
        sendString(s, client, endMsg);
        endAck = waitForAck(s, "ACK:END", TIMEOUT_MS);
        if (!endAck)
            endRetries++;
    }

    cout << "[COMPLETED] " << category << " file '" << fileName << "' transferred successfully!\n" << endl;
}

int main()
{
    cout << "===============================================================" << endl;
    cout << "       UDP BERKELEY SOCKET FILE TRANSFER SERVER" << endl;
    cout << "         (Supports: Script, Text, Audio, Video)               " << endl;
    cout << "===============================================================" << endl;
    cout << "Server listening on UDP Port: " << PORT << endl;
    cout << "Supported Categories:" << endl;
    cout << "  1. SCRIPT : .py, .sh, .js, .bat, .rb, .pl" << endl;
    cout << "  2. TEXT   : .txt, .csv, .md, .log, .json, .xml, .html" << endl;
    cout << "  3. AUDIO  : .wav, .mp3, .aac, .flac, .ogg, .m4a" << endl;
    cout << "  4. VIDEO  : .mp4, .mkv, .avi, .mov, .wmv, .flv, .webm" << endl;
    cout << "===============================================================\n" << endl;

    // Start Winsock (needed once at the start of every Windows socket program).
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cerr << "Server Error: WSAStartup failed." << endl;
        return 1;
    }

    // socket(): create a UDP socket (SOCK_DGRAM = UDP). No connection / handshake exists in UDP.
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET)
    {
        cerr << "Server Error: cannot create socket (error " << WSAGetLastError() << ")." << endl;
        WSACleanup();
        return 1;
    }

    // Do not let Windows report "connection reset" errors on a UDP socket (harmless ICMP messages).
    DWORD bytesReturned = 0;
    BOOL off = FALSE;
    WSAIoctl(s, SIO_UDP_CONNRESET, &off, sizeof(off), NULL, 0, &bytesReturned, NULL, NULL);

    // Port reuse: on Windows a port is free again as soon as the program has ended, so the server can be
    // started again at once. (SO_REUSEADDR is not set: on Windows it would let two servers share one port.)

    // bind(): attach the socket to UDP port 9876 on ALL addresses of this PC.
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);
    if (bind(s, (sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR)
    {
        cerr << "Server Error: bind failed (error " << WSAGetLastError()
             << "). UDP port " << PORT << " is probably already in use." << endl;
        closesocket(s);
        WSACleanup();
        return 1;
    }

    char receiveBuffer[4096];     // memory area into which incoming request packets are copied

    // Server runs forever, serving one request after another.
    while (true)
    {
        cout << ">> Waiting for file request from client..." << endl;

        // recvfrom(): BLOCKS until a UDP datagram arrives; it also tells us WHO sent it (client IP and port).
        sockaddr_in client;
        int clientLen = sizeof(client);
        int n = recvfrom(s, receiveBuffer, sizeof(receiveBuffer), 0, (sockaddr *)&client, &clientLen);
        if (n == SOCKET_ERROR)
        {
            if (WSAGetLastError() == WSAECONNRESET)
                continue;
            cerr << "Server Error: recvfrom failed (error " << WSAGetLastError() << ")." << endl;
            break;
        }

        // Convert the received bytes to text, e.g. 'REQ:FILE:sample_text.txt'.
        string requestMsg = trim(string(receiveBuffer, n));

        cout << "\n[REQUEST RECEIVED] from " << inet_ntoa(client.sin_addr) << ":" << ntohs(client.sin_port) << endl;
        cout << "Message: \"" << requestMsg << "\"" << endl;

        // Client says goodbye: nothing to do, wait for the next request.
        if (_stricmp(requestMsg.c_str(), "EXIT") == 0 || _stricmp(requestMsg.c_str(), "STOP") == 0)
        {
            cout << "Client notified termination." << endl;
            continue;
        }

        // A file request has the form REQ:FILE:<filename>.
        if (requestMsg.compare(0, 9, "REQ:FILE:") == 0)
        {
            // Cut off the first 9 characters ('REQ:FILE:') to get the file name.
            string requestedFile = trim(requestMsg.substr(9));
            // Look up the file and send it to the client.
            handleFileTransfer(s, client, requestedFile);
        }
        else
        {
            // Anything else is an invalid request.
            sendString(s, client, "RESP:INVALID_REQUEST");
        }
    }

    closesocket(s);
    WSACleanup();
    return 0;
}
