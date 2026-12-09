// Experiment 7: Selective Repeat Sliding Window Protocol
//
// Problem Statement:
// Write a program to simulate the Selective Repeat mode of the Sliding Window Protocol in peer-to-peer mode
// and demonstrate the captured packet traces using Wireshark.
// File: Server_SR.java
//
// BEGINNER NOTES:
// Selective Repeat (SR): like Go-Back-N the sender sends a WINDOW of frames (W = 2^(m-1), m = sequence bits),
// but each frame is acknowledged INDIVIDUALLY and the receiver BUFFERS out-of-order frames.
// On a timeout only the ONE missing frame is re-sent (not everything after it).
// Message formats over TCP:  SR:CONFIG:<m>:<totalFrames>   SR:FRAME:<frameNo>:<seqNo>   SR:ACK:<seqNo>:<frameNo>
// Run order: start Server_SR first, then Client_SR in a second window and enter m (e.g. 3) and the number of frames (e.g. 10).

// Input/output classes (BufferedReader, PrintWriter).
import java.io.*;
// Networking classes (Socket, ServerSocket).
import java.net.*;
// Random is used to SIMULATE lost frames and lost ACKs.
import java.util.Random;

// The Selective Repeat receiver.
public class Server_SR {

    public static void main(String[] args) {

        // TCP port the server listens on (the client uses the same port).
        final int PORT = 5000;

        try {
            // Create the TCP server socket: opens the port so a client can connect.
            ServerSocket serverSocket = new ServerSocket(PORT);

            System.out.println("=================================================");
            System.out.println("      SELECTIVE REPEAT (SR) ARQ SERVER");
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

            // Settings filled in when the client's CONFIG message arrives.
            int m = 0;
            int totalFrames = 0;
            int seqSpace = 0;
            int windowSize = 0;

            // Left edge of the receiver window = the next frame that must be delivered in order.
            int rcvBase = 1; // 1-based index of receiver base
            // receivedBuffer[n] = true when frame n has arrived (even if out of order).
            boolean[] receivedBuffer = null;

            // Main loop: read one message at a time.
            while (true) {
                // Wait for a line from the client (null means the connection closed).
                String message = in.readLine();

                // END message or closed connection: transmission finished.
                if (message == null || message.equals("END")) {
                    System.out.println("\n=================================================");
                    System.out.println("Transmission completed. All frames delivered to application layer!");
                    System.out.println("=================================================");
                    break;
                }

                // Handle configuration handshake
                // First message: the client sends m and the total frame count.
                if (message.startsWith("SR:CONFIG:")) {
                    // Split 'SR:CONFIG:m:total' at ':'.
                    String[] parts = message.split(":");
                    m = Integer.parseInt(parts[2]);
                    totalFrames = Integer.parseInt(parts[3]);

                    if (m <= 0) {
                        seqSpace = 1;
                        windowSize = 0;
                    } else {
                        // Sequence numbers run 0 .. 2^m - 1.
                        seqSpace = 1 << m;
                        // Selective Repeat window size is 2^(m-1) for both sender and receiver.
                        windowSize = 1 << (m - 1);
                    }

                    // Show the settings received.
                    System.out.println("----------------- CONFIGURATION -----------------");
                    System.out.println("Sequence Bits (m)       : " + m);
                    System.out.println("Sequence Number Space   : " + (seqSpace <= 1 ? "0" : ("0 to " + (seqSpace - 1)
+ " (Total " + seqSpace + ")")));
                    System.out.println("Sender Window Size (W)  : " + windowSize + " [Formula: 2^(m-1)]");
                    System.out.println("Receiver Window Size (W): " + windowSize + " [Formula: 2^(m-1)]");
                    System.out.println("Total Expected Frames   : " + totalFrames);
                    System.out.println("-------------------------------------------------\n");

                    // Invalid settings: nothing can be sent, stop.
                    if (windowSize <= 0 || totalFrames <= 0) {
                        System.out.println("[ERROR] Window Size is 0 (m = " + m + ") or total frames is invalid! No frames can be transmitted.");
                        System.out.println("Closing session for this connection.\n");
                        break;
                    }

                    // Create the 'frame received' table (index 1..totalFrames).
                    receivedBuffer = new boolean[totalFrames + 1];
                    continue;
                }

                /*
                 * Frame message format:
                 * SR:FRAME:frameNumber:sequenceNumber
                 */
                // A data frame: SR:FRAME:<frameNumber>:<sequenceNumber>.
                if (message.startsWith("SR:FRAME:")) {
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

                    System.out.println("-------------------------------------------------");
                    System.out.println("Received: Frame " + frameNumber + " (Seq No: " + seqNo + ")");
                    // Right edge of the receiver window.
                    int rcvEnd = Math.min(rcvBase + windowSize - 1, totalFrames);
                    System.out.println("Current Receiver Window: [" + rcvBase + " to " + rcvEnd + "]");

                    // Simulate processing delay
                    // Pretend processing takes a little time.
                    Thread.sleep(250);

                    // Simulate frame loss (25% chance)
                    // Roll 0-99; below 25 = 25% chance this frame is 'lost'.
                    int chance = random.nextInt(100);
                    // Frame lost: no ACK is sent, the client will time out for this frame only.
                    if (chance < 25) {
                        System.out.println("!!! [SIMULATION] Frame " + frameNumber + " LOST in transit !!!");
                        System.out.println("No ACK sent. Sender will timeout for this specific frame.");
                        continue;
                    }

                    // Case 1: Frame falls within current receiver window [rcvBase, rcvBase + windowSize - 1]
                    // Case 1: the frame lies inside the receiver window, so accept and buffer it (even if out of order).
                    if (frameNumber >= rcvBase && frameNumber <= rcvEnd) {
                        // Mark this frame as received.
                        receivedBuffer[frameNumber] = true;

                        System.out.println("-> Frame " + frameNumber + " accepted and buffered in receive window.");

                        // Simulate ACK loss (15% chance)
                        // Roll again: 15% chance the ACK is lost.
                        int ackChance = random.nextInt(100);
                        // ACK lost: the client will resend this frame after its timeout.
                        if (ackChance < 15) {
                            System.out.println("!!! [SIMULATION] Individual ACK for Frame " + frameNumber + "LOST in transit !!!");
                        } else {
                            // Build an INDIVIDUAL ACK for exactly this frame.
                            String ackMsg = "SR:ACK:" + seqNo + ":" + frameNumber;
                            System.out.println("Sending: Individual ACK for Frame " + frameNumber + " (Seq: " +
seqNo + ")");
                            // Send the ACK to the client.
                            out.println(ackMsg);
                        }

                        // If frame received is the rcvBase, deliver contiguous buffered frames & slide window
                        // The frame at the left edge arrived: deliver it and all following buffered frames, then slide the window.
                        if (frameNumber == rcvBase) {
                            int oldBase = rcvBase;
                            // Deliver consecutive received frames to the application and move rcvBase forward.
                            while (rcvBase <= totalFrames && receivedBuffer[rcvBase]) {
                                System.out.println("   [DELIVERED] Frame " + rcvBase + " delivered to Application Layer.");
                                rcvBase++;
                            }
                            int newEnd = Math.min(rcvBase + windowSize - 1, totalFrames);
                            System.out.println(">>> Receiver Window SLID: [" + oldBase + " to " + rcvEnd + "] -> [" +
rcvBase + " to " + newEnd + "]");
                        }

                    }
                    // Case 2: Frame is already delivered (duplicate frame due to lost ACK previously)
                    // Case 2: already delivered earlier, so it is a duplicate (our ACK was probably lost).
                    else if (frameNumber < rcvBase && frameNumber >= 1) {
                        System.out.println("-> Duplicate Frame " + frameNumber + " (already delivered).");
                        System.out.println("Re-sending individual ACK for Frame " + frameNumber + " (Seq: " +
seqNo + ")");
                        // Re-send the ACK for the duplicate.
                        out.println("SR:ACK:" + seqNo + ":" + frameNumber);
                    }
                    // Case 3: Outside receiver window
                    // Case 3: frame is outside the receiver window, so it is ignored.
                    else {
                        System.out.println("-> Frame " + frameNumber + " outside receiver window! Discarded.");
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
