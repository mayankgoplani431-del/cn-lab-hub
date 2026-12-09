// Experiment 5: One-Bit Sliding Window Protocol (Stop-and-Wait ARQ)
//
// Problem Statement:
// Write a program to simulate the One-Bit ARQ mode of the Sliding Window Protocol in peer-to-peer mode and
// demonstrate the captured packet traces using Wireshark.
// File: Client_ARQ.java
//
// BEGINNER NOTES:
// This is the ARQ sender. It sends ONE frame, starts a 2 second timer and waits for the matching ACK.
// If no ACK arrives in time (SocketTimeoutException) it retransmits the same frame, until it is acknowledged.
// After each acknowledged frame the 1-bit sequence number flips (0 -> 1 -> 0 ...).
// Run order: start Server_ARQ first, then run this Client_ARQ in a second window. Type text lines; type /stop to finish.

// Input/output classes (BufferedReader, PrintWriter).
import java.io.*;
// Networking classes (Socket, SocketTimeoutException, ConnectException).
import java.net.*;
// Scanner reads what you type on the keyboard.
import java.util.Scanner;

// The ARQ sender program.
public class Client_ARQ {

    public static void main(String[] args) {

        // Address of the server. 127.0.0.1 = this same PC (loopback).
        final String SERVER_IP = "127.0.0.1";
        // Server port number (must match the server's 5000).
        final int PORT = 5000;

        // ARQ timeout = 2 seconds
        // How long (milliseconds) to wait for an ACK before retransmitting.
        final int TIMEOUT = 2000;

        // Keyboard reader.
        Scanner sc = new Scanner(System.in);

        // try/catch around all network code.
        try {

            System.out.println("=================================");
            System.out.println("        1-BIT ARQ CLIENT");
            System.out.println("=================================");

            System.out.println("Connecting to server...");

            /*
             * Connect to server on the same PC.
             */
            // Open a TCP connection to the server (3-way handshake: SYN, SYN-ACK, ACK).
            Socket socket =
                    new Socket(SERVER_IP, PORT);

            /*
             * IMPORTANT:
             *
             * Client will wait only 2 seconds
             * for an ACK.
             */
            // Make read operations give up after TIMEOUT ms by throwing SocketTimeoutException.
            socket.setSoTimeout(TIMEOUT);

            System.out.println(
                    "Connected to server: " +
                    SERVER_IP + ":" + PORT);

            // 'in' reads the ACK lines coming from the server.
            BufferedReader in = new BufferedReader(
                    new InputStreamReader(

                            socket.getInputStream()));

            // 'out' sends frames to the server (true = flush after every println).
            PrintWriter out = new PrintWriter(
                    socket.getOutputStream(), true);

            System.out.println(
                    "\nEnter any text to send, or type '/stop' to exit.");

            /*
             * 1-bit sequence number.
             *
             * Starts with 0.
             */
            // Current sequence bit of the frame being sent. Starts at 0.
            int sequenceBit = 0;

            /*
             * Send frames one by one.
             */
                        // Outer loop: one iteration per message typed by the user.
                        while (true) {

                                System.out.print("\nEnter data: ");
                                // Read one line typed on the keyboard; this will be the frame's data.
                                String data = sc.nextLine();

                                // Typing /stop leaves the loop and ends the session.
                                if (data.equalsIgnoreCase("/stop")) {
                                        break;
                                }

                                // Ignore empty input.
                                if (data.isEmpty()) {
                                        System.out.println("Data cannot be empty.");
                                        continue;
                                }

                // Becomes true only when the correct ACK has arrived.
                boolean acknowledged = false;

                /*
                 * Keep retransmitting until ACK
                 * for this frame is received.
                 */
                // Inner loop = retransmission loop: repeat sending until the ACK arrives.
                while (!acknowledged) {

                    System.out.println(
                            "\n---------------------------------");

                    System.out.println(
                            "Sending data: " + data);

                    System.out.println(
                            "Sequence Bit = " + sequenceBit);

                    System.out.println(
                            "Starting timer...");

                    /*
                     * Message format:
                     *
                     * ARQ:FRAME:sequenceBit:data
                     *
                     * Example:
                        * ARQ:FRAME:0:hello
                     */
                    // Build the frame text: ARQ:FRAME:<sequence bit>:<data>.
                    String frameMessage =
                            "ARQ:FRAME:" +
                                sequenceBit + ":" + data;

                    // Remember the send time so we can print the round-trip time.
                    long startTime =
                            System.currentTimeMillis();

                    /*
                     * Send frame.
                     */
                    // SEND the frame to the server over TCP.
                    out.println(frameMessage);

                    System.out.println(
                            "Sent: " + frameMessage);

                    System.out.println(
                            "Waiting for ACK " +
                            sequenceBit + "...");

                    // Now wait for the ACK; a timeout is handled in the catch below.
                    try {

                        /*
                         * Wait for ACK.
                         *
                         * Because of setSoTimeout(),
                         * this read will wait for maximum
                         * 2 seconds.
                         */
                        // BLOCKS until the server's ACK line arrives, or throws SocketTimeoutException after TIMEOUT ms.
                        String response =
                                in.readLine();

                        // Measure how long the ACK took.
                        long endTime =
                                System.currentTimeMillis();

                        long elapsed =
                                endTime - startTime;

                        System.out.println(
                                "Response received after "
                                + elapsed + " ms");

                        /*
                         * Expected ACK:
                         *
                         * ARQ:ACK:0
                         * OR
                         * ARQ:ACK:1
                         */
                        // The ACK we want: same sequence bit as the frame we sent.
                        String expectedACK =
                                "ARQ:ACK:" +
                                sequenceBit;

                        // Correct ACK received: the frame is delivered.
                        if (response != null &&
                            response.equals(expectedACK)) {

                            System.out.println(
                                    "Received: " + response);

                            System.out.println(
                                    "ACK " +
                                    sequenceBit +
                                    " received.");

                            System.out.println(
                                    "Data successfully delivered.");

                            // Leave the retransmission loop.
                            acknowledged = true;
                        }

                    // TIMEOUT: no ACK within TIMEOUT ms. We do not set acknowledged, so the loop sends the frame again.
                    } catch (SocketTimeoutException e) {

                        /*
                         * ACK did not arrive within
                         * 2 seconds.
                         */

                        System.out.println(
                                "\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");

                        System.out.println(
                                "          TIMEOUT!");

                        System.out.println(
                                "ACK " + sequenceBit +
                                " not received within " +
                                TIMEOUT + " ms.");

                        System.out.println(
                                "Retransmitting data...");

                        System.out.println(
                                "!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");

                    }
                }

                /*
                 * Frame was successfully acknowledged.
                 *
                 * Now toggle the sequence bit.
                 *
                 * 0 -> 1
                 * 1 -> 0
                 */
                // Frame acknowledged: flip the sequence bit (0 -> 1, 1 -> 0) for the next frame.
                sequenceBit = 1 - sequenceBit;

                /*
                 * Small delay before sending
                 * the next frame.
                 */
                // Short pause so the output is easy to follow.
                Thread.sleep(500);
            }

            /*
             * Tell server that all frames are finished.
             */
            // Tell the server there are no more frames.
            out.println("END");

            System.out.println(
                    "\n=================================");
            System.out.println(

                    "All data transmitted successfully.");
            System.out.println(
                    "=================================");

            // Close the TCP connection (FIN packets are sent).
            socket.close();
            sc.close();

        // Raised if nothing is listening on the port: the server was not started.
        } catch (ConnectException e) {

            System.out.println(
                    "\nCould not connect to server.");

            System.out.println(
                    "Make sure Server.java is running first.");

        // Any other error.
        } catch (Exception e) {

            System.out.println(
                    "Client Error: " + e.getMessage());
        }
    }
}
