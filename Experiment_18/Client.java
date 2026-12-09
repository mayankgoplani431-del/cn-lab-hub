// Experiment 18: Multithreaded TCP Chat Application
//
// Problem Statement:
// To develop a multithreaded chat application using TCP sockets that enables clients to exchange messages
// through a server.
// File: Client.java
//
// BEGINNER NOTES:
// Client side of the TCP chat. Run the Server FIRST, then start this Client (you can start several, each in its own window).
// After sending a message, the client waits for an ACK from the server (about 10 s) before the next message can be sent.
// Type 'exit' to leave.

// Input/output classes.
import java.io.*;
// Networking classes (Socket).
import java.net.*;
// Scanner reads keyboard input.
import java.util.Scanner;

// Multithreaded TCP chat client: one thread reads the keyboard and sends, another thread receives messages at the same time.
public class Client {

    // Server address: 127.0.0.1 = this same PC.
    private static final String HOST = "127.0.0.1";
    // Server port (must match the server's 5000).
    private static final int PORT = 5000;

    // Lock used so the sending part can wait until the receiving thread gets the ACK/BUSY reply.
    private static final Object responseLock = new Object();

    // Sequence number of the last ACK/BUSY reply received.
    private static int lastResponseSequence = 0;
    // Type of the last reply: ACK or BUSY.
    private static String lastResponseType = "";

    // Program starts here.
    public static void main(String[] args) throws Exception {
        // Keyboard reader.
        Scanner scanner = new Scanner(System.in);

        System.out.print("Enter client name: ");
        // Ask for your chat name.
        String name = scanner.nextLine();

        // Connect to the server over TCP (3-way handshake).
        Socket socket = new Socket(HOST, PORT);

        // 'in' reads lines from the server.
        BufferedReader in = new BufferedReader(
                new InputStreamReader(socket.getInputStream()));

        // 'out' sends lines to the server (true = auto flush).
        PrintWriter out = new PrintWriter(
                socket.getOutputStream(), true);

        // Introduce ourselves to the server: HELLO|<name>.
        out.println("HELLO|" + name);

        // Receiving thread works independently of keyboard input
        // Create a separate RECEIVER thread, so incoming chat messages appear even while you are typing.
        Thread receiver = new Thread(() -> {
            try {
                String line;

                // Keep reading lines the server sends.
                while ((line = in.readLine()) != null) {

                    // ACK = server accepted and delivered our message; BUSY = server was busy with another message.
                    if (line.startsWith("ACK|") ||
                            line.startsWith("BUSY|")) {

                        // Split 'ACK|<number>' into type and sequence number.
                        String[] parts = line.split("\\|", 2);
                        String type = parts[0];
                        int sequence = Integer.parseInt(parts[1]);

                        // Store the reply and wake up the sending code that is waiting.
                        synchronized (responseLock) {
                            lastResponseType = type;
                            lastResponseSequence = sequence;
                            responseLock.notifyAll();
                        }

                    // A chat message from another user: MSG|<name>|<text>.
                    } else if (line.startsWith("MSG|")) {
                        String[] parts = line.split("\\|", 3);

                        if (parts.length == 3) {
                            System.out.println(
                                    "\n[" + parts[1] + "]: " +
                                    parts[2]);
                        }

                    // The server confirmed our registration.
                    } else if (line.startsWith("WELCOME|")) {
                        System.out.println(
                                "Connected as " + name);
                    }
                }

            // The connection to the server was closed.
            } catch (IOException e) {
                System.out.println("Server connection closed.");
            }
        });

        // Daemon thread: it will not keep the program alive after main ends.
        receiver.setDaemon(true);
        // Start the receiving thread.
        receiver.start();

        // Message counter; each message gets the next number so we can match its ACK.
        int sequence = 0;

        System.out.println(
                "Send a message. Type exit to quit.");

        // Main thread: read a line from the keyboard and send it.
        while (true) {
            System.out.print("You: ");
            // Read what the user typed.
            String message = scanner.nextLine();

            // Typing exit leaves the chat.
            if (message.equalsIgnoreCase("exit")) {
                break;
            }

            // Next message number.
            sequence++;

            // Clear the previous reply before sending.
            synchronized (responseLock) {
                // Reset response state for this message
                lastResponseSequence = 0;
                lastResponseType = "";
            }

            // Send the message as MSG|<sequence>|<text>.
            out.println("MSG|" + sequence + "|" + message);

            System.out.println(
                    "Waiting for server response...");

            // Now wait until the receiver thread gets the ACK/BUSY for THIS message number.
            synchronized (responseLock) {
                while (lastResponseSequence != sequence) {
                    // Sleep until notifyAll() is called by the receiver thread (the server takes about 10 s to ACK).
                    responseLock.wait();
                }

                // ACK: delivered, you may send the next message.
                if (lastResponseType.equals("ACK")) {
                    System.out.println(
                            "ACK received for message " + sequence +
                            ". You may send the next message.");
                } else {
                    System.out.println(
                            "MESSAGE REJECTED: Server is busy " +
                            "waiting for another message's ACK.");
                    System.out.println(
                            "Please try sending again.");
                }
            }
        }

        // Close the TCP connection.
        socket.close();
        scanner.close();
    }
}
