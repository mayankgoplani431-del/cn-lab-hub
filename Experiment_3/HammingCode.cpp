// Experiment 3: Error Detection and Correction Using Hamming Code
//
// Problem Statement:
// Write a program for error detection and correction for 7/8-bit ASCII codes using Hamming code.
// File: HammingCode.cpp
//
// BEGINNER NOTES:
// Hamming code adds extra "parity" bits to the data bits. Parity bits sit at positions
// 1, 2, 4, 8 (powers of 2) of the final code word. The receiver recomputes the parities;
// the result (as a binary number) is the POSITION of the wrong bit, so it can be flipped back.
// XOR (^) of bits gives the parity: it is 1 when the number of 1s is odd (even parity scheme).

#include <iostream>   // cin / cout
#include <string>     // string type
using namespace std;

// Returns the XOR (even parity) of four bit characters ('0' or '1').
// Unused inputs are passed as '0' so they do not change the result.
char parity(char first, char second, char third, char fourth)
{
    // (c - '0') converts the character '0'/'1' into the number 0/1.
    int result = (first - '0') ^ (second - '0') ^
                 (third - '0') ^ (fourth - '0');
    return static_cast<char>('0' + result);   // back to a character
}

// SENDER side: builds the Hamming code word from the data bits.
// 4 data bits -> 7-bit code (Hamming(7,4)); 7 data bits -> 11-bit code.
string hammingEncode(const string &data)
{
    if (data.length() == 4)
    {
        // POSITION CONVENTION (standard Hamming(7,4), positions counted from 1, left to right):
        //   position: 1   2   3   4   5   6   7
        //   content : p1  p2  d0  p4  d1  d2  d3      (d0 = first typed data bit)
        // p1 covers positions 1,3,5,7 -> p1 = d0 ^ d1 ^ d3
        // p2 covers positions 2,3,6,7 -> p2 = d0 ^ d2 ^ d3
        // p4 covers positions 4,5,6,7 -> p4 = d1 ^ d2 ^ d3
        // Even parity: each parity bit makes the number of 1s in its group even.
        char p1 = parity(data[0], data[1], data[3], '0');
        char p2 = parity(data[0], data[2], data[3], '0');
        char p4 = parity(data[1], data[2], data[3], '0');

        // FIX: the data bits must go in the SAME order they were typed (d0,d1,d2,d3).
        // The old code placed them reversed (d3,d2,d1,d0), so the parity bits were
        // computed for different positions than the ones the receiver checks.
        return string() + p1 + p2 + data[0] + p4 +
               data[1] + data[2] + data[3];
    }

    // 7 data bits case: needs 4 parity bits (p1, p2, p4, p8) -> 11-bit code word.
    char p1 = parity(data[0], data[1], data[3], data[4]);
    p1 = parity(p1, data[6], '0', '0');

    char p2 = parity(data[0], data[2], data[3], data[5]);
    p2 = parity(p2, data[6], '0', '0');
    char p4 = parity(data[1], data[2], data[3], '0');
    char p8 = parity(data[4], data[5], data[6], '0');

    // Positions: 1=p1, 2=p2, 3=d, 4=p4, 5..7=d, 8=p8, 9..11=d
    return string() + p1 + p2 + data[0] + p4 + data[1] +
           data[2] + data[3] + p8 + data[4] + data[5] + data[6];
}

// RECEIVER side: recomputes every parity check and returns the position of the bad bit
// (0 means no error).
int findErrorPosition(const string &code)
{
    int error = 0;
    int bitCount = static_cast<int>(code.length());

    // Check each parity position: 1, 2, 4, 8, ...
    for (int parityPosition = 1; parityPosition <= bitCount; parityPosition *= 2)
    {
        int parityValue = 0;
        // XOR all bits whose position has the "parityPosition" bit set in binary.
        for (int position = 1; position <= bitCount; position++)
        {
            if ((position & parityPosition) != 0)
                parityValue ^= code[position - 1] - '0';
        }
        // A failed check (1) adds its weight to the error position number.
        error += parityValue * parityPosition;
    }

    return error;
}

// Detects an error, prints where it is, flips that bit to correct it and returns the fixed code.
string hammingDecode(string code)
{
    int errorPosition = findErrorPosition(code);

    if (errorPosition == 0)
    {
        cout << "No error detected.\n";
    }
    else if (errorPosition <= static_cast<int>(code.length()))
    {
        cout << "Error detected at bit: " << errorPosition << endl;
        // Flip the wrong bit (0 -> 1 or 1 -> 0). Positions count from 1, the string from 0.
        code[errorPosition - 1] = (code[errorPosition - 1] == '0') ? '1' : '0';
        cout << "Error corrected.\n";
    }
    else
    {
        // More than one bit was wrong, Hamming code can only fix a single-bit error.
        cout << "Error position is outside the received code.\n";
    }

    return code;
}

// Removes the parity bits (positions that are powers of 2) to get back the original data.
string extractData(const string &code)
{
    string data;
    for (int position = 1; position <= static_cast<int>(code.length()); position++)
    {
        // (position & (position-1)) == 0 only for powers of 2 -> skip those (they are parity bits).
        if ((position & (position - 1)) != 0)
            data += code[position - 1];
    }
    return data;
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
    string data, received;

    cout << "===== HAMMING ERROR CORRECTION =====\n\n";
    // Step 1: read the data bits from the user.
    cout << "Enter 4-bit or 7-bit binary data: ";
    cin >> data;

    // Only 4 or 7 bit binary input is supported.
    if ((data.length() != 4 && data.length() != 7) || !isBinary(data))
    {
        cout << "Only 4-bit or 7-bit binary data is allowed!\n";
        return 0;
    }

    // Step 2: sender builds the Hamming code word.
    string encoded = hammingEncode(data);

    cout << "\n========== SENDER ==========\n";
    cout << "Original Data : " << data << endl;
    cout << "Hamming Code  : " << encoded << endl;

    // Step 3: the user types the "received" code (change one bit on purpose to test error correction).
    cout << "\n========== RECEIVER ==========\n";
    cout << "Enter received code: ";
    cin >> received;

    if (received.length() != encoded.length() || !isBinary(received))
    {
        cout << "Invalid received code!\n";
        return 0;
    }

    // Step 4: receiver finds and corrects the error, then strips the parity bits.
    string corrected = hammingDecode(received);
    cout << "Corrected Code: " << corrected << endl;
    cout << "Original Data : " << extractData(corrected) << endl;

    return 0;
}
