// Experiment 18: Multithreaded TCP Chat Application
//
// Problem Statement:
// To develop a multithreaded chat application using TCP sockets that enables clients to exchange messages
// through a server.
// File: Server.java
//
// BEGINNER NOTES:
// Server side of a TCP chat. Each client is served by its own thread. Messages are relayed to all other clients.
// Protocol (text lines): HELLO|name  ->  WELCOME|name ;  MSG|seq|text  ->  server sends ACK|seq (after 10 s) or BUSY|seq.
// Only ONE message may be 'in flight' at a time for the whole chat; others get BUSY.
// Run order: 1) start Server FIRST  2) start Client in two or more separate windows  3) type messages.

// Input/output classes (BufferedReader, PrintWriter).
import java.io.*;
// Networking classes (ServerSocket, Socket).
import java.net.*;
// Collections used to keep the list of connected clients.
import java.util.*;

// Multithreaded TCP chat server: every client gets its own thread, and messages are relayed to all other clients.
public class Server {

    // TCP port the server listens on (clients connect to this).
    private static final int PORT = 5000;
    // The server deliberately waits 10 seconds before it ACKs a message (a demo of an application-level ACK / stop-and-wait).
    private static final int ACK_DELAY_MS = 10000; // 10 seconds

    // List of all connected clients. synchronizedList makes it safe to use from several threads at once.
    private static final List<ClientHandler> clients =
            Collections.synchronizedList(new ArrayList<>());

    // Shared state for ALL clients
    // Lock object so that only one thread at a time can change 'messagePending'.
    private static final Object globalLock = new Object();
    // true while one message is still waiting for its ACK; other clients are told BUSY meanwhile.
    private static boolean messagePending = false;

    // Program starts here.
    public static void main(String[] args) throws IOException {
        // Create the TCP server socket on PORT.
        ServerSocket serverSocket = new ServerSocket(PORT);

        System.out.println("TCP Chat Server started on port " + PORT);
        System.out.println("Waiting for clients...");

        // Accept clients forever.
        while (true) {
            // accept() BLOCKS until a new client connects (TCP handshake).
            Socket socket = serverSocket.accept();

            System.out.println("New client connected.");

            // One handler thread per client
            // Start a NEW thread for this client, so the main thread can go back to accepting more clients. Threads = many chats handled at once.
            new Thread(new ClientHandler(socket)).start();
        }
    }

    // Sends a message to every connected client except the one who sent it.
    static void broadcast(String message, ClientHandler sender) {
        // 'synchronized' = only one thread may use the list at a time, so nothing gets corrupted.
        synchronized (clients) {
            for (ClientHandler client : clients) {
                if (client != sender) {
                    client.sendMessage(message);
                }
            }
        }
    }

    // One ClientHandler object serves ONE client in its own thread (Runnable = code a thread can run).
    static class ClientHandler implements Runnable {
        // This client's connection.
        private final Socket socket;
        // Reads lines from this client.
        private BufferedReader in;
        // Writes lines to this client.
        private PrintWriter out;
        // The client's chat name.
        private String name = "Unknown";

        // Constructor: remember the client's socket.
        ClientHandler(Socket socket) {
            this.socket = socket;
        }

        // This code runs in the client's own thread.
        public void run() {
            try {
                // Set up the reader for incoming lines.
                in = new BufferedReader(
                        new InputStreamReader(socket.getInputStream()));

                // Set up the writer for outgoing lines (true = auto flush).
                out = new PrintWriter(
                        socket.getOutputStream(), true);

                // The first line must be HELLO|<name> (the client introduces itself).
                String hello = in.readLine();

                // Anything else: ignore this client.
                if (hello == null || !hello.startsWith("HELLO|")) {
                    return;

                }

                // Take the name after 'HELLO|'.
                name = hello.substring(6);

                synchronized (clients) {
                    // Add this client to the shared list so it receives broadcast messages.
                    clients.add(this);
                }

                // Greet the client.
                out.println("WELCOME|" + name);
                System.out.println(name + " joined the chat.");

                String line;

                // Read this client's messages until it disconnects.
                while ((line = in.readLine()) != null) {
                    // Message format: MSG|<sequenceNumber>|<text>. Split at '|'.
                    String[] parts = line.split("\\|", 3);

                    if (parts.length != 3 ||
                            !parts[0].equals("MSG")) {
                        continue;
                    }

                    // The client's message number; it is returned in the ACK so the client knows which message was acknowledged.
                    int sequence = Integer.parseInt(parts[1]);
                    String message = parts[2];

                    // Atomically check and reserve the global chat
                    // Atomically check-and-set the global 'busy' flag.
                    synchronized (globalLock) {
                        // Another message is still waiting for its ACK: reject this one with BUSY.
                        if (messagePending) {
                            out.println("BUSY|" + sequence);
                            System.out.println(
                                    "Rejected message from " + name +
                                    ": another message awaits ACK.");
                            continue;
                        }

                        // Reserve the chat for this message.
                        messagePending = true;
                    }

                    // This client owns the current pending message
                    // This client owns the pending message now.
                    try {
                        System.out.println(
                                name + " sent: " + message);

                        // Forward the message to all OTHER clients as MSG|<sender name>|<text>.
                        broadcast(
                                "MSG|" + name + "|" + message,
                                this);

                        System.out.println(
                                "Global chat locked for 10 seconds.");

                        // Wait 10 seconds (simulating slow delivery).
                        Thread.sleep(ACK_DELAY_MS);

                        // Application-level ACK to the sender
                        // Send the application-level ACK to the sender.
                        out.println("ACK|" + sequence);

                        System.out.println(
                                "ACK sent to " + name +
                                " for message " + sequence);

                    // Always runs, even after an error: release the lock.
                    } finally {
                        // Always release the global lock
                        synchronized (globalLock) {
                            // Allow the next message.
                            messagePending = false;
                        }

                        System.out.println(
                                "Global chat unlocked.");
                    }
                }

            // The client closed its connection.
            } catch (IOException e) {
                System.out.println(name + " disconnected.");
            // The thread was interrupted while sleeping.
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            // Clean up when this client leaves.
            } finally {
                synchronized (clients) {
                    // Remove it from the shared list.
                    clients.remove(this);
                }

                try {
                    // Close this client's connection.
                    socket.close();
                } catch (IOException ignored) {
                }
            }
        }

        // Sends one line to this client (used by broadcast).
        void sendMessage(String message) {
            out.println(message);
        }
    }
}
