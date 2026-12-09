// Experiment 3: Error Detection and Correction Using Hamming Code
//
// Problem Statement:
// Write a program for error detection and correction for 7/8-bit ASCII codes using Hamming code.
// Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode.
// File: Hamming_Receiver.java   (run this FIRST, then Hamming_Sender)
//
// BEGINNER NOTES:
// This is the RECEIVER (peer 2). It listens on port 6003, accepts one connection and reads one
// 11-bit Hamming code word per line. For each code word it:
//   1. recomputes the 4 parity checks (the "syndrome"),
//   2. reads the syndrome as a binary number = POSITION of the wrong bit (0 = no error),
//   3. flips that bit to correct it,
//   4. removes the parity bits (positions 1,2,4,8) to get the 7 data bits = the ASCII code,
//   5. prints the recovered character.
// Hamming code can correct only ONE wrong bit per code word.

// Input/output classes (BufferedReader, InputStreamReader).
import java.io.*;
// Networking classes (ServerSocket, Socket).
import java.net.*;

public class Hamming_Receiver {

    // Returns the error position (0 = no error) for an 11-character code word of 0/1.
    // Same logic as findErrorPosition() in HammingCode.cpp.
    static int findErrorPosition(String code) {
        int error = 0;
        // Check each parity position 1, 2, 4, 8.
        for (int p = 1; p <= code.length(); p *= 2) {
            int value = 0;
            // XOR all bits whose position number has the bit 'p' set.
            for (int pos = 1; pos <= code.length(); pos++) {
                if ((pos & p) != 0) {
                    value ^= code.charAt(pos - 1) - '0';
                }
            }
            // A failed check adds its weight (1, 2, 4, 8) to the error position.
            error += value * p;
        }
        return error;
    }

    public static void main(String[] args) {

        // Port number to listen on (the sender uses the same one).
        final int PORT = 6003;

        try {
            System.out.println("===== HAMMING RECEIVER (peer to peer) =====");

            // Open the 'door' on port 6003.
            ServerSocket serverSocket = new ServerSocket(PORT);
            System.out.println("Receiver is listening on port " + PORT + "...");

            // Wait here until the sender connects.
            Socket socket = serverSocket.accept();
            System.out.println("Sender connected: " + socket.getInetAddress());

            BufferedReader in = new BufferedReader(
                    new InputStreamReader(socket.getInputStream()));

            StringBuilder message = new StringBuilder();   // the recovered text
            int number = 0;
            String line;

            // Read one line (= one code word) at a time until the sender closes.
            while ((line = in.readLine()) != null) {
                line = line.trim();
                number++;
                System.out.println();
                System.out.println("--- Code word " + number + " ---");
                System.out.println("Received code word : " + line);

                // Only 11-bit binary code words are accepted.
                if (!line.matches("[01]{11}")) {
                    System.out.println("Invalid code word (need 11 bits of 0/1). Skipped.");
                    continue;
                }

                int errorPosition = findErrorPosition(line);
                char[] code = line.toCharArray();

                if (errorPosition == 0) {
                    System.out.println("Syndrome           : 0  -> No error detected.");
                } else {
                    System.out.println("Syndrome           : " + errorPosition
                            + "  -> Error detected at bit: " + errorPosition);
                    // Flip the wrong bit (positions count from 1, the array from 0).
                    code[errorPosition - 1] = (code[errorPosition - 1] == '0') ? '1' : '0';
                    System.out.println("Error corrected.");
                }
                System.out.println("Corrected code word: " + new String(code));

                // Remove the parity bits: keep positions that are NOT powers of 2.
                StringBuilder data = new StringBuilder();
                for (int pos = 1; pos <= 11; pos++) {
                    if ((pos & (pos - 1)) != 0) {
                        data.append(code[pos - 1]);
                    }
                }
                int ascii = Integer.parseInt(data.toString(), 2);
                System.out.println("Data bits          : " + data + "  (ASCII " + ascii + ")");
                System.out.println("Recovered character: '" + (char) ascii + "'");
                message.append((char) ascii);
            }

            System.out.println();
            System.out.println("Sender closed the connection.");
            System.out.println("Recovered message  : " + message);

            socket.close();
            serverSocket.close();

        } catch (Exception e) {
            System.out.println("Error: " + e.getMessage());
        }
    }
}
