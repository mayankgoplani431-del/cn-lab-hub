// Experiment 11a: TCP Socket Programming for Arithmetic and Trigonometric Calculator
//
// Problem Statement:
// To develop a client-server calculator using TCP sockets that performs arithmetic and trigonometric operations
// based on client requests.
// a. Arithmetic Calculator
// File: ServerTCP.cpp
//
// HOW TO COMPILE / RUN (VS Code terminal = PowerShell, inside this folder):
//   Compile :  g++ ServerTCP.cpp -o ServerTCP.exe -lws2_32
//   Run     :  .\ServerTCP.exe          (start the SERVER FIRST, then ClientTCP in a second terminal)
//   Port    :  3312
//
// BEGINNER NOTES:
// TCP arithmetic calculator SERVER: waits for ONE client, receives a request as text, calculates and replies with the result.
// Run order: start this ServerTCP FIRST, then start ClientTCP in a second window.
//
// OUR SIMPLE PROTOCOL: every request and every answer is ONE line of text that ends with a newline character ('\n').
//   client -> server :  "10 + 5\n"        server -> client :  "15\n"        client -> server :  "stop\n"  (end)
//
// BERKELEY SOCKET CALLS USED BY A TCP SERVER, in this order:
//   WSAStartup -> socket -> bind -> listen -> accept -> recv / send ... -> closesocket -> WSACleanup

#include <winsock2.h>   // Windows socket functions
#include <iostream>     // cout
#include <cstring>      // memset
#include <string>       // string
#include <cmath>        // pow, fmod, fabs
#include <cstdio>       // sprintf, snprintf
#include <cstdlib>      // strtod
using namespace std;

const int PORT = 3312;  // the port the server listens on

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

// Finds the operator in text like '10 + 5', computes the answer and returns it as text.
string calculate(const string &expr) {
    // op = the operator found, opIdx = its position in the text.
    char op = ' ';
    int opIdx = -1;

    // Scan for one of + - * / % ^. (i > 0 skips a leading minus sign, e.g. -5 + 3.)
    for (int i = 1; i < (int)expr.size(); i++) {
        char c = expr[i];
        if (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' || c == '^') {
            op = c;
            opIdx = i;
            break;
        }
    }

    // No operator found: reply with a format error.
    if (opIdx == -1)
        return "Error: Invalid format. Use format: <num1> <operator> <num2> (Operators: +, -, *, /, %, ^)";

    // Left number = text before the operator, right number = text after it.
    double num1, num2;
    if (!parseNumber(expr.substr(0, opIdx), num1) || !parseNumber(expr.substr(opIdx + 1), num2))
        return "Error: Invalid numbers in expression '" + expr + "'";
    double result = 0;

    // Do the maths according to the operator.
    switch (op) {
        case '+': result = num1 + num2; break;
        case '-': result = num1 - num2; break;
        case '*': result = num1 * num2; break;
        case '/':                                          // Division: guard against dividing by zero.
            if (num2 == 0) return "Error: Division by zero is undefined!";
            result = num1 / num2;
            break;
        case '%':                                          // Modulo (remainder): guard against zero as well.
            if (num2 == 0) return "Error: Modulo by zero is undefined!";
            result = fmod(num1, num2);
            break;
        case '^': result = pow(num1, num2); break;         // Power: num1 to the power num2.
        default:
            return string("Error: Unsupported operator '") + op + "'";
    }

    // Print whole numbers without a decimal part (15 instead of 15.0).
    if (fabs(result) < 9.0e18 && result == (double)(long long)result)
        return to_string((long long)result);
    return numToText(result);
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
    cout << "       ARITHMETIC CALCULATOR SERVER (TCP)" << endl;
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
        // Wait for the next expression from the client.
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
        cout << "Received expression from client: " << input << endl;

        // Do the calculation (see calculate() above).
        string response = calculate(trim(input));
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
