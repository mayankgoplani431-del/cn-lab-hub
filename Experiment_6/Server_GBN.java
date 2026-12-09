// Experiment 6: Go-Back-N Sliding Window Protocol
//
// Problem Statement:
// Write a program to simulate the Go-Back-N mode of the Sliding Window Protocol in peer-to-peer mode and
// demonstrate the captured packet traces using Wireshark.
// File: Server_GBN.java
//
// BEGINNER NOTES:
// Go-Back-N (GBN): the sender may send up to N = 2^m - 1 frames in a row WITHOUT waiting for each ACK
// (m = number of sequence-number bits). The receiver only accepts frames IN ORDER and sends cumulative ACKs.
// If a frame or ACK is lost the sender times out and goes BACK to the oldest unacknowledged frame (base),
// re-sending that frame and every frame after it.
// Message formats over TCP:  GBN:CONFIG:<m>:<totalFrames>   GBN:FRAME:<frameNo>:<seqNo>   GBN:ACK:<nextExpectedSeq>:<lastAckedFrame>
// Run order: start Server_GBN first, then Client_GBN in a second window and enter m (e.g. 3) and the number of frames (e.g. 10).

// Input/output classes (BufferedReader, PrintWriter).
import java.io.*;
// Networking classes (Socket, ServerSocket).
import java.net.*;
// Random is used to SIMULATE lost frames and lost ACKs.
import java.util.Random;

// The GBN receiver.
public class Server_GBN {

    public static void main(String[] args) {

        // TCP port the server listens on (client uses the same port).
        final int PORT = 5000;

        try {
            // Create the TCP server socket: opens the port so a client can connect.
            ServerSocket serverSocket = new ServerSocket(PORT);

            System.out.println("=================================================");
            System.out.println("          GO-BACK-N (GBN) ARQ SERVER");
            System.out.println("=================================================");
            System.out.println("Server started... Listening on port: " + PORT);
            System.out.println("Waiting for client connection...\n");

            // accept() waits (blocks) until the client connects.
            Socket socket = serverSocket.accept();
            System.out.println("Client connected: " + socket.getInetAddress() + "\n");

            // 'in' reads text lines from the client.
            BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()));
            // 'out' sends text lines (ACKs) to the client; true = auto flush.
            PrintWriter out = new PrintWriter(socket.getOutputStream(), true);

            // Random number generator for the loss simulation.
            Random random = new Random();

            // Configuration values, filled in when the client sends its CONFIG message.
            int m = 0;
            int totalFrames = 0;
            int seqSpace = 0;
            int windowSize = 0;

            // The next frame number (starting at 1) that the receiver will accept - receiver window size is 1.
            int expectedFrame = 1; // 1-based index of next expected frame
            // The last frame that was accepted in order.
            int lastAckedFrame = 0;

            // Main loop: read one message at a time.
            while (true) {
                // Wait for a line from the client (null means connection closed).
                String message = in.readLine();

                // END message or closed connection means the transmission is complete.
                if (message == null || message.equals("END")) {
                    System.out.println("\n=================================================");
                    System.out.println("Transmission completed. All frames received!");
                    System.out.println("=================================================");
                    break;
                }

                // Handle initial configuration
                // First message: the client tells us m and the total number of frames.
                if (message.startsWith("GBN:CONFIG:")) {
                    // Split 'GBN:CONFIG:m:total' at ':'.
                    String[] parts = message.split(":");
                    m = Integer.parseInt(parts[2]);
                    totalFrames = Integer.parseInt(parts[3]);

                    if (m <= 0) {
                        seqSpace = 1;
                        windowSize = 0;
                    } else {
                        // Sequence numbers range over 0 .. 2^m - 1 (1 << m means 2 to the power m).
                        seqSpace = 1 << m;
                        // GBN sender window size N = 2^m - 1.
                        windowSize = seqSpace - 1;
                    }

                    // Show the configuration the server received.
                    System.out.println("----------------- CONFIGURATION -----------------");
                    System.out.println("Sequence Bits (m)     : " + m);
                    System.out.println("Sequence Number Space : " + (seqSpace <= 1 ? "0" : ("0 to " + (seqSpace -
1))));
                    System.out.println("Sender Window Size (N): " + windowSize + " [Formula: 2^m - 1]");
                    System.out.println("Receiver Window Size  : 1");
                    System.out.println("Total Expected Frames : " + totalFrames);
                    System.out.println("-------------------------------------------------\n");

                    // A window of 0 means no frame can be sent, so stop.
                    if (windowSize <= 0) {
                        System.out.println("[ERROR] Sender Window Size is 0 (m = " + m + ")! No frames can be transmitted.");
                        System.out.println("Closing session for this connection.\n");
                        break;
                    }
                    continue;
                }

                /*
                 * Frame message format:
                 * GBN:FRAME:frameNumber:sequenceNumber
                 */
                // A data frame: GBN:FRAME:<frameNumber>:<sequenceNumber>.
                if (message.startsWith("GBN:FRAME:")) {
                    // Split the frame text into its fields.
                    String[] parts = message.split(":");
                    if (parts.length != 4) {
                        System.out.println("Invalid format: " + message);
                        continue;
                    }

                    // Which frame this is (1, 2, 3 ...).
                    int frameNumber = Integer.parseInt(parts[2]);
                    // Its sequence number = (frame number - 1) mod 2^m.
                    int seqNo = Integer.parseInt(parts[3]);

                    // The sequence number the receiver is waiting for.
                    int expectedSeq = (expectedFrame - 1) % seqSpace;

                    System.out.println("-------------------------------------------------");
                    System.out.println("Received: Frame " + frameNumber + " (Seq No: " + seqNo + ")");
                    System.out.println("Expected: Frame " + expectedFrame + " (Seq No: " + expectedSeq + ")");

                    // Simulate processing delay
                    // Pretend processing takes a little time.
                    Thread.sleep(300);

                    // Simulate packet loss (25% chance)
                    // Roll a number 0-99. Below 25 = 25% chance the frame is 'lost'.
                    int chance = random.nextInt(100);
                    // Frame lost: send NO ACK so that the client times out and goes back.
                    if (chance < 25) {
                        System.out.println("!!! [SIMULATION] Frame " + frameNumber + " LOST / CORRUPTED in transit !!!");
                        System.out.println("No ACK sent. Sender will timeout.");
                        continue;
                    }

                    // Check if received frame is the expected in-order frame
                    // In-order frame: accept it.
                    if (frameNumber == expectedFrame && seqNo == expectedSeq) {
                        System.out.println("-> Frame " + frameNumber + " ACCEPTED!");

                        // Remember that this frame is now acknowledged.
                        lastAckedFrame = expectedFrame;
                        // Now wait for the next frame.
                        expectedFrame++;
                        int nextExpectedSeq = (expectedFrame - 1) % seqSpace;

                        // Simulate ACK loss (15% chance)
                        // Roll another number: 15% chance the ACK itself is lost.
                        int ackChance = random.nextInt(100);
                        // ACK lost: the frame was accepted but the client will not know.
                        if (ackChance < 15) {
                            System.out.println("!!! [SIMULATION] ACK for Frame " + frameNumber + " LOST in transit !!!");
                            continue;
                        }

                        // Send cumulative ACK
                        // Build a cumulative ACK: it tells the sender everything up to lastAckedFrame arrived.
                        String ackMsg = "GBN:ACK:" + nextExpectedSeq + ":" + lastAckedFrame;
                        System.out.println("Sending: Cumulative ACK for Frame " + lastAckedFrame + " (NextExpected Seq: " + nextExpectedSeq + ")");
                        // Send the ACK to the client.
                        out.println(ackMsg);

                    // Frame is OUT OF ORDER (an earlier one was lost). GBN receiver discards it.
                    } else {
                        // Out of order frame (discarded because receiver window size = 1 in GBN)
                        System.out.println("-> Out-of-order Frame! Expected Frame " + expectedFrame + ", received Frame " + frameNumber);
                        System.out.println("-> Discarding Frame " + frameNumber + ".");

                        // Re-send ACK for last acknowledged frame to trigger fast recovery / acknowledge already received frames
                        // Re-send the ACK for the last good frame so the sender knows where we are.
                        if (lastAckedFrame > 0) {
                            int nextExpectedSeq = (expectedFrame - 1) % seqSpace;
                            String ackMsg = "GBN:ACK:" + nextExpectedSeq + ":" + lastAckedFrame;
                            System.out.println("Re-sending ACK for last valid Frame " + lastAckedFrame + " (Seq: " +
nextExpectedSeq + ")");
                            out.println(ackMsg);
                        }
                    }
                }
            }

            // Close the connection when finished.
            socket.close();
            serverSocket.close();

        // Print any error.
        } catch (Exception e) {
            System.out.println("Server Error: " + e.getMessage());
            e.printStackTrace();
        }

    }
}
