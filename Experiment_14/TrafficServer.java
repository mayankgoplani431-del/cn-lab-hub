// Experiment 14: Analysis of Ethernet, IP, TCP, and UDP Packet Formats
//
// Problem Statement:
// To capture and analyze Ethernet, IP, TCP, and UDP packet formats using Wireshark or Fiddler in wired or
// wireless networks.
// File: TrafficServer.java
//
// BEGINNER NOTES:
// Purpose: generate one TCP conversation and one UDP datagram on the loopback (127.0.0.1) so you can capture them in Wireshark
// and study the Ethernet, IP, TCP and UDP headers. This is the SERVER half; TrafficClient is the other half.
// Run order: 1) start Wireshark capture (loopback adapter)  2) run TrafficServer FIRST  3) run TrafficClient in a second window.

// Input/output classes (BufferedReader, IOException).
import java.io.*;
// Networking classes (ServerSocket, Socket, DatagramSocket, DatagramPacket).
import java.net.*;

// A tiny server that listens on one TCP port AND one UDP port, so Wireshark can capture both protocols.
public class TrafficServer {
    // TCP port number the server listens on.
    private static final int TCP_PORT = 65432;
    // UDP port number the server listens on.
    private static final int UDP_PORT = 65433;

    // Program starts here.
    public static void main(String[] args) {
        System.out.println("[Server] Initializing background listener sockets...");

        // 1. Thread for TCP Server Engine
        // Thread 1 handles TCP. A thread lets the TCP and UDP parts wait at the same time.
        Thread tcpEngine = new Thread(() -> {
            // Open a TCP server socket on TCP_PORT (closed automatically at the end).
            try (ServerSocket serverSocket = new ServerSocket(TCP_PORT)) {
                System.out.println("[Server] TCP Socket bound to port " + TCP_PORT + ". Awaiting handshake...");
                // accept() BLOCKS until the client connects. The TCP 3-way handshake (SYN, SYN-ACK, ACK) appears in Wireshark here.
                Socket connectionSocket = serverSocket.accept(); // Blocks until client connects

                // Reader for the text the client sends.
                BufferedReader inputReader = new BufferedReader(new
InputStreamReader(connectionSocket.getInputStream()));
                // Read the client's message line (the TCP data packet in Wireshark).
                inputReader.readLine(); // Process incoming stream payload
                // Close the connection (FIN packets in Wireshark).
                connectionSocket.close();

                System.out.println("[Server] TCP transaction completed successfully.");
            // Print any TCP error.
            } catch (IOException e) {
                System.err.println("TCP Server Exception: " + e.getMessage());
            }
        });
        // Start the TCP thread.
        tcpEngine.start();

        // 2. Thread for UDP Server Engine
        // Thread 2 handles UDP.
        Thread udpEngine = new Thread(() -> {
            // Open a UDP socket on UDP_PORT. UDP has no handshake.
            try (DatagramSocket udpSocket = new DatagramSocket(UDP_PORT)) {
                System.out.println("[Server] UDP Socket bound to port " + UDP_PORT + ". Awaiting datagram...");
                // Buffer where the incoming datagram will be stored.
                byte[] incomingBuffer = new byte[1024];
                // Packet object that will hold the datagram.
                DatagramPacket incomingPacket = new DatagramPacket(incomingBuffer, incomingBuffer.length);
                // BLOCKS until one UDP datagram arrives.
                udpSocket.receive(incomingPacket); // Blocks until a packet arrives
                System.out.println("[Server] UDP packet received cleanly.");
            // Print any UDP error.
            } catch (IOException e) {
                System.err.println("UDP Server Exception: " + e.getMessage());
            }
        });
        // Start the UDP thread.
        udpEngine.start();
    }
}
