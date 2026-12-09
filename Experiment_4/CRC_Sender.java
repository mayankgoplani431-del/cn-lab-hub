// Experiment 4: Error Detection using CRC
//
// Problem Statement:
// Write a program for error detection and correction using CRC.
// Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode.
// File: CRC_Sender.java   (run CRC_Receiver FIRST, then this program)
//
// BEGINNER NOTES:
// This is the SENDER (peer 1). You type the data bits and the generator bits (CRC.cpp style,
// for example data 100100 and generator 1101).
// The sender appends (generator length - 1) zeros to the data and divides by the generator
// using XOR (binary long division). The remainder is the CRC. Transmitted message = data + CRC.
// You may flip ONE bit on purpose to imitate noise. The line sent over TCP has the form
//         <generator>:<message bits>        e.g.   1101:100100001
// to 127.0.0.1 port 6004, so the receiver knows which generator to divide by.

// Input/output classes (PrintWriter, OutputStreamWriter).
import java.io.*;
// Networking class (Socket).
import java.net.*;
// Scanner reads what you type on the keyboard.
import java.util.Scanner;

public class CRC_Sender {

    // Binary long division. Returns the remainder (generator length - 1 bits) of 'bits' / 'generator'.
    // Same method as calculateCRC()/checkCRC() in CRC.cpp.
    static String remainder(String bits, String generator) {
        char[] work = bits.toCharArray();
        int g = generator.length();
        for (int i = 0; i <= work.length - g; i++) {
            if (work[i] == '1') {
                // XOR the generator into the data starting at position i.
                for (int j = 0; j < g; j++) {
                    work[i + j] = (work[i + j] == generator.charAt(j)) ? '0' : '1';
                }
            }
        }
        // The last (g - 1) bits are the remainder.
        return new String(work).substring(work.length - g + 1);
    }

    // True if the text has only 0s and 1s.
    static boolean isBinary(String s) {
        return s.matches("[01]+");
    }

    public static void main(String[] args) {

        // Receiver address (this same PC) and port (must match the receiver).
        final String HOST = "127.0.0.1";
        final int PORT = 6004;

        Scanner sc = new Scanner(System.in);

        try {
            System.out.println("===== CRC SENDER (peer to peer) =====");

            System.out.print("Enter binary data: ");
            String data = sc.nextLine().trim();
            System.out.print("Enter binary generator (press Enter for 1101): ");
            String generator = sc.nextLine().trim();
            if (generator.length() == 0) {
                generator = "1101";   // default generator x^3 + x^2 + 1
            }

            // The generator must be binary, at least 2 bits, and start with 1.
            if (!isBinary(data) || !isBinary(generator) || generator.length() < 2 || generator.charAt(0) != '1') {
                System.out.println("Invalid binary data or generator!");
                return;
            }

            // Sender: append zeros, divide, the remainder is the CRC.
            String zeros = "0".repeat(generator.length() - 1);
            String crc = remainder(data + zeros, generator);
            String transmitted = data + crc;

            System.out.println();
            System.out.println("Original Data    : " + data);
            System.out.println("Generator        : " + generator);
            System.out.println("CRC              : " + crc);
            System.out.println("Transmitted Data : " + transmitted);

            // Optionally flip ONE bit to simulate a channel error.
            System.out.print("Which bit position to flip (1-" + transmitted.length() + ", 0 = none): ");
            int pos = Integer.parseInt(sc.nextLine().trim());
            if (pos >= 1 && pos <= transmitted.length()) {
                char[] c = transmitted.toCharArray();
                c[pos - 1] = (c[pos - 1] == '0') ? '1' : '0';   // positions count from 1
                transmitted = new String(c);
                System.out.println("Bit " + pos + " flipped on purpose -> " + transmitted);
            }

            // Connect to the receiver (TCP 3-way handshake) and send ONE text line.
            Socket socket = new Socket(HOST, PORT);
            PrintWriter out = new PrintWriter(
                    new OutputStreamWriter(socket.getOutputStream()), true);
            out.println(generator + ":" + transmitted);
            System.out.println("Sent: " + generator + ":" + transmitted);

            // Close the connection (TCP FIN).
            socket.close();
            System.out.println("Message sent. Connection closed.");

        } catch (ConnectException e) {
            System.out.println("Cannot connect. Start CRC_Receiver first.");
        } catch (Exception e) {
            System.out.println("Error: " + e.getMessage());
        }
    }
}
