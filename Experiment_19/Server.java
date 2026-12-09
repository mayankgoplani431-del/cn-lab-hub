// Experiment 19: Multithreaded UDP Chat Application
//
// Problem Statement:
// To develop a multithreaded chat application using UDP sockets for message exchange between multiple clients
// and a server.
// File: Server.java
//
// BEGINNER NOTES:
// UDP chat server. UDP is connectionless: there is no handshake and no delivery guarantee, so the server keeps its own list of clients.
// Protocol (text datagrams): HELLO|name, MSG|name|text, EXIT|name from clients; WELCOME|name and MSG|name|text to clients.
// Run order: 1) start Server FIRST  2) start Client in two or more separate windows  3) type messages.

// Networking classes: DatagramSocket, DatagramPacket (UDP).
import java.net.*;
// Used to convert text to bytes and back as UTF-8.
import java.nio.charset.StandardCharsets;
// Map type that remembers insertion order.
import java.util.LinkedHashMap;
// Map interface.
import java.util.Map;

// Multithreaded UDP chat server: keeps a list of clients and forwards each message to all the other clients.
public class Server {

    // UDP port the server listens on (clients send to this).
    private static final int PORT = 5001;

    // Stores each client's address and name
    // Address book: each client's address (IP + port) mapped to its name. UDP has no connections, so the server must remember who joined.
    private static final Map<SocketAddress, String> clients =
            new LinkedHashMap<>();

    // Program starts here.
    public static void main(String[] args) throws Exception {
        // Create a UDP socket on PORT.
        DatagramSocket serverSocket = new DatagramSocket(PORT);

        System.out.println("UDP Chat Server started on port " + PORT);
        System.out.println("Waiting for clients...");

        // Memory where each incoming datagram is stored.
        byte[] buffer = new byte[4096];

        // Receive datagrams forever.
        while (true) {
            // Packet object that will hold the next datagram.
            DatagramPacket packet =
                    new DatagramPacket(buffer, buffer.length);

            // BLOCKS until a datagram arrives from any client.
            serverSocket.receive(packet);

            // Copy the received bytes before reusing the buffer
            // Copy the bytes out of the shared buffer so the next datagram can reuse the buffer safely.
            byte[] data = new byte[packet.getLength()];
            System.arraycopy(packet.getData(), packet.getOffset(),
                    data, 0, packet.getLength());

            // Who sent it (IP + port); needed to identify the client and to reply.
            SocketAddress sender = packet.getSocketAddress();

            // Convert the bytes to text.
            String message = new String(
                    data, StandardCharsets.UTF_8);

            // Process each datagram in its own thread
            // Process each datagram in its own thread so one slow message cannot block the others.
            Thread handler = new Thread(() -> {
                // Only one thread at a time may change the client list.
                synchronized (clients) {
                    processMessage(
                            serverSocket, sender, message);
                }
            });

            // Start the thread.
            handler.start();
        }
    }

    // Decides what to do with a message: HELLO (join), EXIT (leave) or MSG (chat text).
    private static void processMessage(
            DatagramSocket socket,
            SocketAddress sender,
            String message) {

        try {
            // A new client registers: HELLO|<name>.
            if (message.startsWith("HELLO|")) {
                String name = message.substring(6);
                // Add the client to the address book.
                clients.put(sender, name);

                // Confirm with a WELCOME datagram.
                send(socket, sender, "WELCOME|" + name);

                System.out.println(name + " joined the chat.");
                return;

            }

            // A client leaves: remove it from the address book.
            if (message.startsWith("EXIT|")) {
                String name = clients.remove(sender);

                if (name != null) {
                    System.out.println(name + " left the chat.");
                }
                return;
            }

            // A chat message: MSG|<name>|<text>.
            if (message.startsWith("MSG|")) {
                String[] parts = message.split("\\|", 3);

                // Ignore malformed messages and messages from clients that never joined.
                if (parts.length < 3 ||
                        !clients.containsKey(sender)) {
                    return;
                }

                String name = clients.get(sender);
                String text = parts[2];

                System.out.println(name + ": " + text);

                // Forward to all other clients
                // Forward the message to every client except the sender.
                for (Map.Entry<SocketAddress, String> entry
                        : clients.entrySet()) {

                    if (!entry.getKey().equals(sender)) {
                        // Send one UDP datagram to that client.
                        send(socket, entry.getKey(),
                                "MSG|" + name + "|" + text);
                    }
                }
            }

        // Report errors without stopping the server.
        } catch (Exception e) {
            System.out.println(
                    "Could not process datagram: " + e.getMessage());
        }
    }

    // Helper: sends a text message as one UDP datagram to the given address.
    private static void send(
            DatagramSocket socket,
            SocketAddress destination,
            String message) throws Exception {

        // Convert text to bytes.
        byte[] data = message.getBytes(StandardCharsets.UTF_8);

        // Build the datagram with its destination.
        DatagramPacket packet = new DatagramPacket(
                data, data.length, destination);

        // Send it.
        socket.send(packet);
    }
}
