// Experiment 11b: TCP Socket Programming for Arithmetic and Trigonometric Calculator
//
// Problem Statement:
// To develop a client-server calculator using TCP sockets that performs arithmetic and trigonometric operations
// based on client requests.
// b. Trignometric Calculator
// File: ServerTCP.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal = PowerShell, inside this folder):
//   Compile :  g++ ServerTCP.cpp -o ServerTCP.exe -lws2_32
//   Run     :  .\ServerTCP.exe          (start the SERVER FIRST, then ClientTCP in a second terminal)
//   Port    :  3313
//
// BEGINNER NOTES:
// TCP trigonometric calculator SERVER: waits for ONE client, receives a request as text, calculates and replies with the result.
// Run order: start this ServerTCP FIRST, then start ClientTCP in a second window.
//
// OUR SIMPLE PROTOCOL: every request and every answer is ONE line of text that ends with a newline character ('\n').
//   client -> server :  "sin 30\n"        server -> client :  "0.500000\n"        client -> server :  "stop\n"  (end)
//
// BERKELEY SOCKET CALLS USED BY A TCP SERVER, in this order:
//   WSAStartup -> socket -> bind -> listen -> accept -> recv / send ... -> closesocket -> WSACleanup

#include <winsock2.h>   // Windows socket functions
#include <iostream>     // cout
#include <cstring>      // memset
#include <string>       // string
#include <sstream>      // istringstream: split text into words
#include <cmath>        // sin, cos, tan, fabs, fmod
#include <cstdio>       // sprintf, snprintf
#include <cstdlib>      // strtod
using namespace std;

const int PORT = 3313;  // the port the server listens on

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

// Send ONE text line (text + '\n'). send() may send less than asked, so loop.
bool sendLine(SOCKET s, const string &text) {
    string msg = text + "\n";
    int sent = 0;
    while (sent < (int)msg.size()) {
        int n = send(s, msg.c_str() + sent, (int)msg.size() - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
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

// (This helper is only for pretty printing: it is not part of the socket code, you may skip reading it.)
// Turn a decimal number into text with the SHORTEST digits that still give the same number back
// (0.1 + 0.2 -> 0.30000000000000004, 10 / 4 -> 2.5, 1 / 3 -> 0.3333333333333333).
// Numbers from 0.001 up to 10 million are written plainly; bigger or smaller ones as 1.2345E10.
string numToText(double d) {
    if (d != d) return "NaN";                              // not a number
    if (d > 1e308 * 10) return "Infinity";
    if (d < -1e308 * 10) return "-Infinity";
    if (d == 0) return (1.0 / d < 0) ? "-0.0" : "0.0";

    // Find the smallest number of digits (1..17) that reads back as exactly the same double.
    char buf[64];
    for (int p = 1; p <= 17; p++) {
        sprintf(buf, "%.*e", p - 1, d);
        if (strtod(buf, NULL) == d) break;
    }
    // buf looks like "-1.2345e+002": split sign, digits and exponent.
    string s = buf;
    bool neg = (s[0] == '-');
    if (neg) s = s.substr(1);
    size_t epos = s.find('e');
    int exp10 = atoi(s.c_str() + epos + 1);
    string mant = s.substr(0, epos);
    string digits = "";
    for (size_t i = 0; i < mant.size(); i++) if (mant[i] != '.') digits += mant[i];
    while (digits.size() > 1 && digits[digits.size() - 1] == '0') digits.erase(digits.size() - 1);

    string out;
    double a = fabs(d);
    if (a >= 1e-3 && a < 1e7) {
        if (exp10 >= 0) {
            string ip = digits.substr(0, (size_t)exp10 + 1);
            while ((int)ip.size() < exp10 + 1) ip += '0';
            string fp = ((int)digits.size() > exp10 + 1) ? digits.substr((size_t)exp10 + 1) : "0";
            out = ip + "." + fp;
        } else {
            out = "0." + string((size_t)(-exp10 - 1), '0') + digits;
        }
    } else {
        out = digits.substr(0, 1) + "." + (digits.size() > 1 ? digits.substr(1) : "0") + "E" + to_string(exp10);
    }
    return neg ? "-" + out : out;
}

// Convert text to a double. Returns false if the text is not a valid number.
bool parseNumber(const string &text, double &value) {
    string t = trim(text);
    if (t.empty()) return false;
    char *end;
    value = strtod(t.c_str(), &end);
    return *end == '\0';                                   // the whole text must be used
}

// Reads 'function angle [rad]', computes it and returns the result as text.
string calculateTrig(const string &input) {
    // Expected formats: "sin 30", "cos 45", "tan 60 deg", "sin 1.57 rad", "sin(30)"
    // Remove brackets so 'sin(30)' also works, then split into words.
    string cleaned = "";
    for (size_t i = 0; i < input.size(); i++) {
        if (input[i] == '(') cleaned += ' ';
        else if (input[i] != ')') cleaned += input[i];
    }
    cleaned = trim(cleaned);
    istringstream words(cleaned);
    string parts[3];
    int count = 0;
    string w;
    while (words >> w) {
        if (count < 3) parts[count] = w;
        count++;
    }

    if (count < 2)
        return "Error: Invalid format. Use: <function> <angle> [deg/rad] (e.g., 'sin 30', 'cos 45', 'tan 60 deg')";

    // func = sin/cos/tan/cot/sec/cosec; the angle is the second word.
    string func = toLower(parts[0]);
    double angle;
    if (!parseNumber(parts[1], angle))
        return "Error: Invalid angle value in '" + input + "'";

    // Angles are DEGREES unless the word 'rad' is added at the end.
    bool isRadians = (count >= 3 && toLower(parts[2]) == "rad");

    // sin(), cos(), tan() need radians, so convert degrees to radians (radians = degrees x pi / 180).
    double rad = isRadians ? angle : angle * 0.017453292519943295;
    double result = 0;

    // Angle in degrees reduced to 0..360, used to detect undefined cases such as tan 90.
    double deg = isRadians ? angle * 57.29577951308232 : angle;
    double normalizedDeg = fmod(fmod(deg, 360.0) + 360.0, 360.0);

    bool at0or180 = fabs(normalizedDeg - 0) < 1e-6 || fabs(normalizedDeg - 180) < 1e-6 || fabs(normalizedDeg - 360) < 1e-6;
    bool at90or270 = fabs(normalizedDeg - 90) < 1e-6 || fabs(normalizedDeg - 270) < 1e-6;

    // Choose the trigonometric function.
    if (func == "sin") {
        result = sin(rad);
    } else if (func == "cos") {
        result = cos(rad);
    } else if (func == "tan") {                            // tan is undefined at 90 and 270 degrees.
        if (at90or270) return "Undefined (tan " + numToText(angle) + " deg tends to infinity)";
        result = tan(rad);
    } else if (func == "cot") {                            // cot = 1/tan, undefined at 0, 180, 360.
        if (at0or180) return "Undefined (cot " + numToText(angle) + " deg is undefined)";
        result = 1.0 / tan(rad);
    } else if (func == "sec") {                            // sec = 1/cos, undefined at 90 and 270.
        if (at90or270) return "Undefined (sec " + numToText(angle) + " deg is undefined)";
        result = 1.0 / cos(rad);
    } else if (func == "cosec" || func == "csc") {         // cosec (csc) = 1/sin, undefined at 0, 180, 360.
        if (at0or180) return "Undefined (cosec " + numToText(angle) + " deg is undefined)";
        result = 1.0 / sin(rad);
    } else {
        return "Error: Unknown trigonometric function '" + func + "'. Supported: sin, cos, tan, cot, sec, cosec";
    }

    // Clean tiny floating-point errors (e.g. sin 180 gives 1e-16 instead of 0).
    if (fabs(result) < 1e-12) result = 0.0;
    else if (fabs(result - 1.0) < 1e-12) result = 1.0;
    else if (fabs(result + 1.0) < 1e-12) result = -1.0;

    // Whole numbers are printed without decimals, others with 6 decimals.
    if (fabs(result) < 9.0e18 && result == (double)(long long)result)
        return to_string((long long)result);
    char buf[64];
    sprintf(buf, "%.6f", result);
    return string(buf);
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
    cout << "      TRIGONOMETRIC CALCULATOR SERVER (TCP)" << endl;
    cout << "=================================================" << endl;
    cout << "Server listening on port " << PORT << "..." << endl;
    cout << "Waiting for client connection...\n" << endl;

    // 5) accept(): BLOCKS until the client connects. Also learns the client's address.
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

    // Serve requests one after another until 'stop'.
    while (true) {
        // Wait for the next request from the client.
        string input;
        if (!recvLine(client, input)) {
            cout << "Server Error: connection to the client was lost." << endl;
            break;
        }
        // 'stop' means the client wants to finish: leave the loop.
        if (toLower(trim(input)) == "stop") {
            cout << "\nClient requested termination ('stop'). Closing connection..." << endl;
            break;
        }
        cout << "Received request from client: " << input << endl;

        // Do the calculation (see calculateTrig() above).
        string response = calculateTrig(trim(input));
        cout << "Sending result to client: " << response << "\n" << endl;

        // Send the result (or an error message) back to the client.
        sendLine(client, response);
    }

    // Close the sockets (TCP FIN) and shut Winsock down.
    closesocket(client);
    closesocket(listenSock);
    WSACleanup();
    cout << "Server shut down successfully." << endl;
    return 0;
}
