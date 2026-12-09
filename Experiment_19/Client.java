// Experiment 19: Multithreaded UDP Chat Application
//
// Problem Statement:
// To develop a multithreaded chat application using UDP sockets for message exchange between multiple clients
// and a server.
// File: Client.java
//
// BEGINNER NOTES:
// UDP chat client. Run the Server FIRST, then start this Client (you can start several, each in its own window).
// Messages are sent at once; UDP gives no acknowledgement or delivery guarantee. Type 'exit' to leave.

// Networking classes: DatagramSocket, DatagramPacket (UDP).
import java.net.*;
// Used to convert text to bytes and back as UTF-8.
import java.nio.charset.StandardCharsets;
// Scanner reads keyboard input.
import java.util.Scanner;

// UDP chat client: a receiver thread shows incoming messages while the main thread sends what you type.
public class Client {

    // Server address: 127.0.0.1 = this same PC.
    private static final String HOST = "127.0.0.1";
    // Server UDP port (must match the server's 5001).
    private static final int PORT = 5001;

    // Program starts here.
    public static void main(String[] args) throws Exception {
        // Keyboard reader.
        Scanner scanner = new Scanner(System.in);

        System.out.print("Enter client name: ");
        // Ask for your chat name.
        String name = scanner.nextLine();

        // Turn the host text into an address object.
        InetAddress serverAddress = InetAddress.getByName(HOST);

        // One UDP socket for sending and receiving
        // One UDP socket for both sending and receiving; the OS assigns a free local port. No connection is made.
        DatagramSocket socket = new DatagramSocket();

        // Receiver thread
        // Receiver thread: waits for datagrams so messages appear even while you are typing.
        Thread receiver = new Thread(() -> {
            // Memory for incoming datagrams.
            byte[] buffer = new byte[4096];

            try {
                // Keep receiving until the socket is closed.
                while (!socket.isClosed()) {
                    // Packet object that will hold the datagram.
                    DatagramPacket packet =
                            new DatagramPacket(buffer, buffer.length);

                    // BLOCKS until a datagram arrives.
                    socket.receive(packet);

                    // Convert the received bytes to text.
                    String message = new String(
                            packet.getData(),
                            packet.getOffset(),

                            packet.getLength(),
                            StandardCharsets.UTF_8);

                    // The server confirmed our registration.
                    if (message.startsWith("WELCOME|")) {
                        System.out.println(
                                "Connected to UDP chat as " + name);
                    // A chat message from another user: MSG|<name>|<text>.
                    } else if (message.startsWith("MSG|")) {
                        String[] parts = message.split("\\|", 3);

                        if (parts.length == 3) {
                            System.out.println(
                                    "\n[" + parts[1] + "]: " + parts[2]);
                            System.out.print("You: ");
                        }
                    }
                }
            // Receiver stops when the socket is closed (normal at exit).
            } catch (Exception e) {
                if (!socket.isClosed()) {
                    System.out.println(
                            "Receiver stopped: " + e.getMessage());
                }
            }
        });

        // Daemon thread: does not keep the program alive after main ends.
        receiver.setDaemon(true);
        // Start the receiver thread.
        receiver.start();

        // Register this client with the server
        // Register with the server by sending HELLO|<name>.
        send(socket, serverAddress, "HELLO|" + name);

        System.out.println("Type messages. Enter exit to leave.");

        // Main thread: read a line from the keyboard and send it.
        while (true) {
            System.out.print("You: ");
            // Read what the user typed.
            String message = scanner.nextLine();

            // Typing exit tells the server and leaves.
            if (message.equalsIgnoreCase("exit")) {
                send(socket, serverAddress, "EXIT|" + name);
                break;
            }

            // Send immediately; no application-level ACK wait
            // Send the chat message immediately. UDP gives no ACK, so we do not wait.
            send(socket, serverAddress, "MSG|" + name + "|" + message);
        }

        // Close the socket.
        socket.close();
        scanner.close();
    }

    // Helper: sends a text message as one UDP datagram to the server.
    private static void send(
            DatagramSocket socket,
            InetAddress address,
            String message) throws Exception {

        // Convert the text to bytes.
        byte[] data = message.getBytes(StandardCharsets.UTF_8);

        // Build the datagram with the server's address and port.
        DatagramPacket packet = new DatagramPacket(
                data, data.length, address, PORT);

        // Send it.
        socket.send(packet);
    }
}
