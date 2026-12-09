// Experiment 4: Error Detection using CRC
//
// Problem Statement:
// Write a program for error detection and correction using CRC.
// Demonstrate the packets captured traces using Wireshark Packet Analyzer Tool for peer to peer mode.
// File: CRC_Receiver.java   (run this FIRST, then CRC_Sender)
//
// BEGINNER NOTES:
// This is the RECEIVER (peer 2). It listens on port 6004 and reads lines of the form
//         <generator>:<message bits>        e.g.   1101:100100001
// It divides the whole message (data + CRC) by the generator using XOR long division.
// Remainder all zeros -> NO ERROR DETECTED. Any 1 in the remainder -> ERROR DETECTED.
// CRC only DETECTS errors; it does not say which bit is wrong (the receiver would ask for a resend).

// Input/output classes (BufferedReader, InputStreamReader).
import java.io.*;
// Networking classes (ServerSocket, Socket).
import java.net.*;

public class CRC_Receiver {

    // Binary long division, returns the remainder (generator length - 1 bits).
    static String remainder(String bits, String generator) {
        char[] work = bits.toCharArray();
        int g = generator.length();
        for (int i = 0; i <= work.length - g; i++) {
            if (work[i] == '1') {
                for (int j = 0; j < g; j++) {
                    work[i + j] = (work[i + j] == generator.charAt(j)) ? '0' : '1';
                }
            }
        }
        return new String(work).substring(work.length - g + 1);
    }

    public static void main(String[] args) {

        // Port number to listen on (the sender uses the same one).
        final int PORT = 6004;

        try {
            System.out.println("===== CRC RECEIVER (peer to peer) =====");

            ServerSocket serverSocket = new ServerSocket(PORT);
            System.out.println("Receiver is listening on port " + PORT + "...");

            // Wait until the sender connects.
            Socket socket = serverSocket.accept();
            System.out.println("Sender connected: " + socket.getInetAddress());

            BufferedReader in = new BufferedReader(
                    new InputStreamReader(socket.getInputStream()));

            String line;
            while ((line = in.readLine()) != null) {
                line = line.trim();
                System.out.println();
                System.out.println("Received line    : " + line);

                // Split "<generator>:<message>" at the colon.
                String[] parts = line.split(":");
                if (parts.length != 2 || !parts[0].matches("1[01]+") || !parts[1].matches("[01]+")
                        || parts[1].length() < parts[0].length()) {
                    System.out.println("Invalid message. Skipped.");
                    continue;
                }
                String generator = parts[0];
                String message = parts[1];

                String rem = remainder(message, generator);
                System.out.println("Generator        : " + generator);
                System.out.println("Received message : " + message);
                System.out.println("Remainder        : " + rem);
                if (rem.matches("0+")) {
                    System.out.println("Status           : NO ERROR DETECTED");
                    // The data is the message without the last (generator length - 1) CRC bits.
                    System.out.println("Data             : "
                            + message.substring(0, message.length() - generator.length() + 1));
                } else {
                    System.out.println("Status           : ERROR DETECTED");
                }
            }

            System.out.println();
            System.out.println("Sender closed the connection.");
            socket.close();
            serverSocket.close();

        } catch (Exception e) {
            System.out.println("Error: " + e.getMessage());
        }
    }
}
