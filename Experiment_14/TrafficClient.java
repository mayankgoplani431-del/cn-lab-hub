// Experiment 14: Analysis of Ethernet, IP, TCP, and UDP Packet Formats
//
// Problem Statement:
// To capture and analyze Ethernet, IP, TCP, and UDP packet formats using Wireshark or Fiddler in wired or
// wireless networks.
// File: TrafficClient.java
//
// BEGINNER NOTES:
// This is the CLIENT half. It sends one TCP message (port 65432) and one UDP message (port 65433) to TrafficServer
// so that Wireshark can capture them. Run TrafficServer FIRST, then this TrafficClient.

// Input/output classes (PrintWriter).
import java.io.*;
// Networking classes (Socket, DatagramSocket, DatagramPacket).
import java.net.*;

// Client that sends one TCP message and one UDP message to TrafficServer.
public class TrafficClient {
    // Where to send: 127.0.0.1 = this same PC (loopback).
    private static final String TARGET_HOST = "127.0.0.1"; // Loopback Target IP
    // TCP port of the server (must match TrafficServer).
    private static final int TCP_TARGET_PORT = 65432;
    // UDP port of the server (must match TrafficServer).
    private static final int UDP_TARGET_PORT = 65433;

    // Program starts here.
    public static void main(String[] args) {
        System.out.println("[Client] Initializing packet generation sequence...");
        try {
            // STEP A: Fire TCP Connection Packets
            System.out.println("[Client] Establishing connection stream to port " + TCP_TARGET_PORT);
            // STEP A (TCP): connecting performs the 3-way handshake: SYN, SYN-ACK, ACK. The streams are closed automatically at the end.
            try (Socket tcpSocket = new Socket(TARGET_HOST, TCP_TARGET_PORT);
                 PrintWriter nativeWriter = new PrintWriter(tcpSocket.getOutputStream(), true)) {
                // Send one line of text: this is the TCP data packet ([PSH, ACK]). Leaving the block closes the connection (FIN).
                nativeWriter.println("ANALYSIS_OF_TCP_PACKET_FORMAT");
            }

            // Standardize timing separation between protocols
            // Wait 0.8 s so the TCP and UDP packets are easy to tell apart in Wireshark.
            Thread.sleep(800);

            // STEP B: Fire UDP Connectionless Datagram Packets
            System.out.println("[Client] Dispatching datagram envelope to port " + UDP_TARGET_PORT);
            // STEP B (UDP): create a UDP socket. No handshake, no connection.
            try (DatagramSocket udpSocket = new DatagramSocket()) {
                // The text that will be sent in the UDP datagram.
                String dynamicPayload = "ANALYSIS_OF_UDP_PACKET_FORMAT";
                // Convert the text to bytes.
                byte[] rawPayloadBytes = dynamicPayload.getBytes();
                // Turn the IP text into an address object.
                InetAddress destinationIP = InetAddress.getByName(TARGET_HOST);

                // Build the datagram: data, length, destination IP and port.
                DatagramPacket outboundPacket = new DatagramPacket(
                    rawPayloadBytes, rawPayloadBytes.length, destinationIP, UDP_TARGET_PORT
                );
                // SEND the single UDP datagram.
                udpSocket.send(outboundPacket);
            }

            System.out.println("[Client] Traffic generation pipeline completed execution.");
        // Print any error (for example if the server is not running).
        } catch (Exception exception) {
            System.err.println("Client Execution Failure: " + exception.getMessage());
        }
    }
}
