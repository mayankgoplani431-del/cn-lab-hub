// Experiment 3: Error Detection and Correction Using Hamming Code
//
// Problem Statement:
// Write a program for error detection and correction for 7/8-bit ASCII codes using Hamming code.
// Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode.
// File: Hamming_Sender.java   (run Hamming_Receiver FIRST, then this program)
//
// BEGINNER NOTES:
// This is the SENDER (peer 1). You type some text. Every character has a 7-bit ASCII code
// (for example 'A' = 65 = 1000001). Each 7-bit code is turned into an 11-bit Hamming code word
// (4 parity bits p1,p2,p4,p8 are added at positions 1,2,4,8, even parity).
// Layout (same as HammingCode.cpp):  p1 p2 d0 p4 d1 d2 d3 p8 d4 d5 d6
// You may flip ONE bit of ONE code word on purpose to imitate noise on the channel.
// Each code word is sent as one text line, such as 00100001001, over TCP to the receiver
// on 127.0.0.1 port 6003. Wireshark can capture these packets on the loopback adapter.

// Input/output classes (PrintWriter, OutputStreamWriter).
import java.io.*;
// Networking class (Socket).
import java.net.*;
// Scanner reads what you type on the keyboard.
import java.util.Scanner;

public class Hamming_Sender {

    // Even parity of up to 4 bits: returns 1 if the number of 1s is odd, else 0 (this is XOR).
    static int parity(int a, int b, int c, int d) {
        return a ^ b ^ c ^ d;
    }

    // Builds the 11-bit Hamming code word (as a String of 0/1) from 7 data bits (a String of 0/1).
    // This is the same calculation as hammingEncode() in HammingCode.cpp.
    static String encode(String data) {
        // Convert the characters '0'/'1' into numbers 0/1.
        int[] d = new int[7];
        for (int i = 0; i < 7; i++) {
            d[i] = data.charAt(i) - '0';
        }
        // Each parity bit covers the positions that have its bit set in the position number.
        int p1 = parity(d[0], d[1], d[3], d[4]) ^ d[6];   // positions 1,3,5,7,9,11
        int p2 = parity(d[0], d[2], d[3], d[5]) ^ d[6];   // positions 2,3,6,7,10,11
        int p4 = parity(d[1], d[2], d[3], 0);             // positions 4,5,6,7
        int p8 = parity(d[4], d[5], d[6], 0);             // positions 8,9,10,11
        // Positions: 1=p1 2=p2 3=d0 4=p4 5=d1 6=d2 7=d3 8=p8 9=d4 10=d5 11=d6
        return "" + p1 + p2 + d[0] + p4 + d[1] + d[2] + d[3] + p8 + d[4] + d[5] + d[6];
    }

    public static void main(String[] args) {

        // Receiver address: 127.0.0.1 = this same PC (loopback).
        final String HOST = "127.0.0.1";
        // Port number (must match the receiver).
        final int PORT = 6003;

        Scanner sc = new Scanner(System.in);

        try {
            System.out.println("===== HAMMING SENDER (peer to peer) =====");

            // Step 1: read the text to send.
            System.out.print("Enter text to send (ASCII): ");
            String text = sc.nextLine();
            if (text.length() == 0) {
                System.out.println("Nothing to send.");
                return;
            }

            // Step 2: build one code word per character.
            String[] codes = new String[text.length()];
            for (int i = 0; i < text.length(); i++) {
                int ascii = text.charAt(i) & 0x7F;   // keep only the low 7 bits
                // Integer.toBinaryString gives e.g. 1000001; pad with zeros on the left up to 7 bits.
                String bits = String.format("%7s", Integer.toBinaryString(ascii)).replace(' ', '0');
                codes[i] = encode(bits);
                System.out.println("Character '" + text.charAt(i) + "'  ASCII " + ascii
                        + "  7-bit " + bits + "  Hamming code " + codes[i]);
            }

            // Step 3: optionally flip ONE bit to simulate a channel error.
            System.out.print("Which character number to corrupt (1-" + text.length() + ", 0 = none): ");
            int which = Integer.parseInt(sc.nextLine().trim());
            if (which >= 1 && which <= text.length()) {
                System.out.print("Which bit position to flip (1-11): ");
                int pos = Integer.parseInt(sc.nextLine().trim());
                if (pos >= 1 && pos <= 11) {
                    char[] c = codes[which - 1].toCharArray();
                    // Flip the bit (positions count from 1, the array from 0).
                    c[pos - 1] = (c[pos - 1] == '0') ? '1' : '0';
                    codes[which - 1] = new String(c);
                    System.out.println("Bit " + pos + " of character " + which
                            + " flipped on purpose -> " + codes[which - 1]);
                }
            }

            // Step 4: connect to the receiver (TCP 3-way handshake: SYN, SYN-ACK, ACK).
            Socket socket = new Socket(HOST, PORT);
            PrintWriter out = new PrintWriter(
                    new OutputStreamWriter(socket.getOutputStream()), true);   // true = auto flush

            // Step 5: send each code word as one text line.
            for (int i = 0; i < codes.length; i++) {
                out.println(codes[i]);
                System.out.println("Sent code word " + (i + 1) + ": " + codes[i]);
            }

            // Step 6: close the connection (TCP FIN).
            socket.close();
            System.out.println("All code words sent. Connection closed.");

        } catch (ConnectException e) {
            System.out.println("Cannot connect. Start Hamming_Receiver first.");
        } catch (Exception e) {
            System.out.println("Error: " + e.getMessage());
        }
    }
}
