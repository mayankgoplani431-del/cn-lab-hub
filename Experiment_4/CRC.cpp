// Experiment 4: Error Detection using CRC
//
// Problem Statement:
// Write a program for error detection and correction using CRC.
// File: CRC.cpp
//
// BEGINNER NOTES:
// CRC (Cyclic Redundancy Check): the sender appends (generator length - 1) zeros to the data and
// divides it by the generator using XOR (binary long division). The remainder is the CRC and is
// appended to the data. The receiver divides the whole message by the same generator;
// if the remainder is all zeros there is no error, otherwise an error was detected.

#include <iostream>   // cin / cout
#include <string>     // string type
using namespace std;

// One XOR step of the division: XORs the generator into 'data' starting at index 'position'.
// Same bits -> 0, different bits -> 1.
void XOR(string &data, const string &generator, int position)
{
    for (int i = 0; i < static_cast<int>(generator.length()); i++)
    {
        data[position + i] =
            (data[position + i] == generator[i]) ? '0' : '1';
    }
}

// SENDER: computes the CRC bits for the data.
string calculateCRC(const string &data, const string &generator)
{
    int generatorLength = static_cast<int>(generator.length());
    // Append (generatorLength - 1) zeros to make room for the remainder.
    string remainder = data + string(generatorLength - 1, '0');

    // Binary long division: whenever the leading bit is 1, XOR the generator in there.
    for (int i = 0; i <= static_cast<int>(remainder.length()) - generatorLength; i++)
    {
        if (remainder[i] == '1')
            XOR(remainder, generator, i);
    }

    // The last (generatorLength - 1) bits are the CRC remainder.
    return remainder.substr(remainder.length() - generatorLength + 1);
}

// RECEIVER: divides the received message by the generator. Returns true if remainder is all 0s.
bool checkCRC(string received, const string &generator)
{
    int generatorLength = static_cast<int>(generator.length());

    // Same division as the sender, this time on the full received message (data + CRC).
    for (int i = 0; i <= static_cast<int>(received.length()) - generatorLength; i++)
    {
        if (received[i] == '1')
            XOR(received, generator, i);
    }

    // Look at the remainder (the last bits). Any 1 there means an error was detected.
    for (int i = static_cast<int>(received.length()) - generatorLength + 1;
         i < static_cast<int>(received.length()); i++)
    {
        if (received[i] == '1')
            return false;
    }

    return true;
}

// Checks that the string contains only 0s and 1s.
bool isBinary(const string &value)
{
    for (char bit : value)
    {
        if (bit != '0' && bit != '1')
            return false;
    }
    return true;
}

int main()
{
    string data, generator, received;

    cout << "===== CRC ERROR DETECTION =====\n\n";
    // Step 1: read the data and the generator polynomial (as bits) from the user.
    cout << "Enter binary data: ";
    cin >> data;

    cout << "Enter binary generator: ";
    cin >> generator;

    // The generator must be binary, at least 2 bits long, and start with 1.
    if (!isBinary(data) || !isBinary(generator) || generator.length() < 2 || generator[0] != '1')
    {
        cout << "Invalid binary data or generator!\n";
        return 0;
    }

    // Step 2: sender computes the CRC and builds the transmitted message = data + CRC.
    string crc = calculateCRC(data, generator);
    string transmitted = data + crc;

    cout << "\n========== SENDER ==========\n";
    cout << "Original Data    : " << data << endl;
    cout << "CRC              : " << crc << endl;
    cout << "Transmitted Data : " << transmitted << endl;

    // Step 3: user types the received message (change a bit on purpose to see an error detected).
    cout << "\n========== RECEIVER ==========\n";
    cout << "Enter received message: ";
    cin >> received;

    if (!isBinary(received) || received.length() < generator.length())
    {
        cout << "Invalid received message!\n";
        return 0;
    }

    // Step 4: receiver checks the message and prints the result.
    if (checkCRC(received, generator))
        cout << "Status           : NO ERROR DETECTED\n";
    else
        cout << "Status           : ERROR DETECTED\n";

    return 0;
}
