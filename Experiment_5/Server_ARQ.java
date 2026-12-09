// Experiment 5: One-Bit Sliding Window Protocol (Stop-and-Wait ARQ)
//
// Problem Statement:
// Write a program to simulate the One-Bit ARQ mode of the Sliding Window Protocol in peer-to-peer mode and
// demonstrate the captured packet traces using Wireshark.
// File: Server_ARQ.java
//
// BEGINNER NOTES:
// One-Bit Sliding Window = Stop-and-Wait ARQ: the sender sends ONE frame, then waits for an ACK.
// Each frame carries a 1-bit sequence number (0 or 1, alternating). If the ACK does not arrive in time (timeout),
// the sender sends the SAME frame again. The receiver uses the bit to tell a new frame from a duplicate.
// Frame format sent over TCP:  ARQ:FRAME:<seqBit>:<data>     ACK format:  ARQ:ACK:<seqBit>
// Run order: start the SERVER first (Server_ARQ), then the CLIENT (Client_ARQ).

// Input/output classes: BufferedReader, PrintWriter, etc.
import java.io.*;
// Networking classes: Socket, ServerSocket, etc.
import java.net.*;

// The ARQ receiver. It listens for frames and answers each with an ACK.
public class Server_ARQ {

    public static void main(String[] args) {

        // Port number the server listens on. The client must use the same number (5000).
        final int PORT = 5000;

        // try/catch so any network error is printed instead of crashing.
        try {

            System.out.println("=================================");
            System.out.println("        1-BIT ARQ SERVER");
            System.out.println("=================================");

            // Create TCP ServerSocket
            // Create a TCP server socket bound to PORT: this opens the 'door' clients can connect to.
            ServerSocket serverSocket = new ServerSocket(PORT);

            System.out.println(
                    "Server is listening on port " + PORT + "..."
            );

            System.out.println(
                    "Waiting for client connection..."
            );

            // Accept client connection
            // accept() BLOCKS (waits) until a client connects (TCP 3-way handshake happens here). Returns the socket for that client.
            Socket socket = serverSocket.accept();

            System.out.println(
                    "Client connected: " +
                    socket.getInetAddress()
            );

            // Receive messages from client
            // 'in' reads text lines that the client sends us over the socket.
            BufferedReader in = new BufferedReader(
                    new InputStreamReader(
                            socket.getInputStream()
                    )
            );

            // Send messages to client

            // 'out' writes text lines back to the client (true = flush automatically after each println, so ACKs go out at once).
            PrintWriter out = new PrintWriter(
                    socket.getOutputStream(),
                    true
            );

            // Initially expecting sequence bit 0
            // The sequence bit we expect next. Starts at 0, flips after every good frame.
            int expectedBit = 0;

            // Main loop: handle one frame per iteration until the client says END or disconnects.
            while (true) {

                // Receive frame
                // Wait for one line (one frame) from the client. Returns null if the client closed the connection.
                String message = in.readLine();

                // Client disconnected
                // Client disconnected, stop the loop.
                if (message == null) {
                    break;
                }

                // End communication
                // The client sends END when it has no more data, so we stop.
                if (message.equals("END")) {

                    System.out.println(
                            "\nAll frames received."
                    );

                    break;
                }

                System.out.println(
                        "\n---------------------------------"
                );

                System.out.println(
                        "Received: " + message
                );

                /*
                 * Expected format:
                 *
                 * ARQ:FRAME:sequenceBit:data
                 *
                 * Example:
                 * ARQ:FRAME:0:hello
                 */

                // Split the frame 'ARQ:FRAME:<bit>:<data>' at ':' into 4 parts (the data part may itself contain ':').
                String[] parts = message.split(":", 4);

                // Only process messages that really look like ARQ frames.
                if (parts.length == 4 &&
                        parts[0].equals("ARQ") &&
                        parts[1].equals("FRAME")) {

                    // Convert the sequence bit text ('0' or '1') into a number.
                    int sequenceBit =
                            Integer.parseInt(parts[2]);

                    String data = parts[3];

                    System.out.println(
                            "Data = " + data
                    );

                    System.out.println(
                            "Sequence Bit = " + sequenceBit
                    );

                    /*
                     * Check if received sequence bit
                     * is the expected bit.
                     */

                    // Right sequence bit = a NEW frame: accept it and acknowledge it.
                    if (sequenceBit == expectedBit) {

                        System.out.println(
                                "Correct frame received. Delivering data: " + data
                        );

                        // Create ACK
                        // Build the ACK carrying the same sequence bit as the frame being acknowledged.
                        String ackMessage =
                                "ARQ:ACK:" + sequenceBit;

                        // Send ACK
                        // Send the ACK to the client over TCP.
                        out.println(ackMessage);

                        System.out.println(
                                "Sending ACK: " +
                                ackMessage
                        );

                        /*
                         * Toggle expected bit
                         *

                         * 0 -> 1
                         * 1 -> 0
                         */

                        // Flip the expected bit (0 becomes 1, 1 becomes 0) ready for the next new frame.
                        expectedBit = 1 - expectedBit;

                    // Wrong bit = a DUPLICATE frame (our earlier ACK was probably lost). Do not deliver the data again.
                    } else {

                        /*
                         * Duplicate frame received.
                         *
                         * Send ACK again.
                         */

                        System.out.println("Duplicate frame received. Discarding data: " + data);

                        // Re-send the ACK so the client can move on.
                        String ackMessage =
                                "ARQ:ACK:" + sequenceBit;

                        out.println(ackMessage);

                        System.out.println(
                                "Re-sending ACK: " +
                                ackMessage
                        );
                    }
                }

                System.out.println(
                        "---------------------------------"
                );
            }

            // Close the connection and the listening socket when finished.
            socket.close();
            serverSocket.close();

        // Any error (e.g. port already in use) ends up here and is printed.
        } catch (Exception e) {

            System.out.println(
                    "Server Error: " +
                    e.getMessage()
            );
        }
    }
}
