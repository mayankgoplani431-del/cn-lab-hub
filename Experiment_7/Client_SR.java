// Experiment 7: Selective Repeat Sliding Window Protocol
//
// Problem Statement:
// Write a program to simulate the Selective Repeat mode of the Sliding Window Protocol in peer-to-peer mode
// and demonstrate the captured packet traces using Wireshark.
// File: Client_SR.java
//
// BEGINNER NOTES:
// This is the Selective Repeat SENDER: sends a window of frames, keeps a separate timer for every frame,
// and re-sends only the frame whose timer expired. ACKs are individual (one per frame).
// Run order: start Server_SR FIRST, then run this Client_SR. Enter m (e.g. 3) and total frames (e.g. 10).

// Input/output classes.
import java.io.*;
// Networking classes (Socket, SocketTimeoutException).
import java.net.*;
// Scanner for keyboard input.
import java.util.*;

// The Selective Repeat sender.
public class Client_SR {

    public static void main(String[] args) {

        // Server address: 127.0.0.1 = this same PC.
        final String SERVER_IP = "127.0.0.1";
        // Server TCP port.
        final int PORT = 5000;
        // Retransmission timeout per frame (ms).
        final int TIMEOUT = 2000; // Timeout per frame in ms

        // Reads keyboard input.
        Scanner sc = new Scanner(System.in);

        try {
            System.out.println("=================================================");
            System.out.println("      SELECTIVE REPEAT (SR) ARQ CLIENT");
            System.out.println("=================================================");

            System.out.print("Enter number of sequence bits (m): ");
            // Ask the user for m, the number of sequence-number bits.
            int m = sc.nextInt();

            // m must be at least 1 for Selective Repeat (window 2^(m-1) would be 0). Explain and quit.
            if (m <= 0) {
                System.out.println("\n-------------------------------------------------");
                System.out.println("Sequence Bits (m)       : " + m);
                System.out.println("Sender Window Size (W)  : 0 [Formula: 2^(m-1)]");
                System.out.println("Receiver Window Size (W): 0 [Formula: 2^(m-1)]");
                System.out.println("-------------------------------------------------");
                System.out.println("\n[ERROR] Window size is 0 (or non-positive).");
                System.out.println("In Selective Repeat ARQ, Window Size W = 2^(m-1).");
                System.out.println("When m = 0 (or m < 1), Window Size is 0. No frames can be transmitted with a window size of 0.");
                System.out.println("Selective Repeat requires m >= 1 (Window Size >= 1). Transmission aborted.");
                sc.close();
                return;
            }

            // Dynamic calculation of sequence space and window size for Selective Repeat
            // Number of different sequence numbers = 2^m.
            int seqSpace = 1 << m;          // 2^m
            // Selective Repeat window size = 2^(m-1).
            int windowSize = 1 << (m - 1);  // 2^(m-1)

            System.out.println("\n-------------------------------------------------");
            System.out.println("Sequence Bits (m)      : " + m);
            System.out.println("Sequence Number Space  : 0 to " + (seqSpace - 1) + " (Total " + seqSpace + ")");
            System.out.println("Sender Window Size (W) : " + windowSize + " [Formula: 2^(m-1)]");
            System.out.println("Receiver Window Size   : " + windowSize + " [Formula: 2^(m-1)]");
            System.out.println("-------------------------------------------------");

            // Safety check.
            if (windowSize <= 0) {
                System.out.println("\n[ERROR] Sender Window Size is 0. Cannot transmit frames with window size 0.");
                System.out.println("Transmission aborted.");
                sc.close();
                return;
            }

            System.out.print("\nEnter total number of frames to transmit: ");
            // Ask how many frames to send.
            int totalFrames = sc.nextInt();

            // Need at least one frame.
            if (totalFrames <= 0) {
                System.out.println("\n[ERROR] Total number of frames must be greater than 0. Transmission aborted.");
                sc.close();
                return;
            }

            System.out.println("\nConnecting to server at " + SERVER_IP + ":" + PORT + "...");
            // Connect to the server over TCP (3-way handshake).
            Socket socket = new Socket(SERVER_IP, PORT);
            // Short socket timeout so we can poll both incoming ACKs and check per-frame timeouts
            // Reads wait at most 100 ms, so the loop keeps running and can check per-frame timers (non-blocking style).
            socket.setSoTimeout(100);

            System.out.println("Connected to server successfully!\n");

            // 'in' reads ACKs from the server.
            BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()));
            // 'out' sends frames to the server.
            PrintWriter out = new PrintWriter(socket.getOutputStream(), true);

            // Handshake configuration
            // Send the settings (m, number of frames) to the server first.
            out.println("SR:CONFIG:" + m + ":" + totalFrames);

            // Frame tracking state
            // acked[n] = true once frame n was acknowledged.
            boolean[] acked = new boolean[totalFrames + 1];

            // sent[n] = true once frame n was sent at least once.
            boolean[] sent = new boolean[totalFrames + 1];
            // sentTime[n] = time frame n was last sent (used for its own timer).
            long[] sentTime = new long[totalFrames + 1];

            // Oldest unacknowledged frame = left edge of the sender window.
            int base = 1;

            // Repeat until all frames are acknowledged.
            while (base <= totalFrames) {

                // Current time, used for timeout checks.
                long now = System.currentTimeMillis();

                // Send all new unsent frames within sender window
                // Step 1: send every frame in the window that has not been sent yet.
                for (int frame = base; frame < base + windowSize && frame <= totalFrames; frame++) {
                    if (!sent[frame] && !acked[frame]) {
                        // Sequence number = (frame number - 1) mod 2^m.
                        int seqNo = (frame - 1) % seqSpace;
                        // Frame text: SR:FRAME:<frameNo>:<seqNo>.
                        String msg = "SR:FRAME:" + frame + ":" + seqNo;

                        System.out.println("[SENDER] Sending Frame " + frame + " (Seq No: " + seqNo + ")");
                        // Send the frame.
                        out.println(msg);

                        // Remember it has been sent.
                        sent[frame] = true;
                        sentTime[frame] = System.currentTimeMillis();
                        // Small gap so the output/trace is readable.
                        Thread.sleep(150);
                    }
                }

                // Check for individual timeouts in the window
                // Step 2: check each outstanding frame for its OWN timeout.
                for (int frame = base; frame < base + windowSize && frame <= totalFrames; frame++) {
                    if (sent[frame] && !acked[frame]) {
                        // This frame waited too long without an ACK.
                        if (now - sentTime[frame] >= TIMEOUT) {
                            int seqNo = (frame - 1) % seqSpace;
                            System.out.println("\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
                            System.out.println("       TIMEOUT for Frame " + frame + " (Seq No: " + seqNo + ")!");
                            System.out.println("Selective Retransmission: Retransmitting ONLY Frame " + frame + "...");
                            System.out.println("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");

                            // Selective retransmission: re-send ONLY this frame.
                            String msg = "SR:FRAME:" + frame + ":" + seqNo;
                            out.println(msg);
                            sentTime[frame] = System.currentTimeMillis();
                            Thread.sleep(150);
                        }
                    }
                }

                // Receive incoming individual ACKs
                // Step 3: look for an incoming ACK (waits at most 100 ms).
                try {
                    // Read one ACK line, or time out after 100 ms.
                    String response = in.readLine();

                    // An individual ACK: SR:ACK:<seqNo>:<frameNumber>.
                    if (response != null && response.startsWith("SR:ACK:")) {
                        // Format: SR:ACK:<seqNo>:<frameNumber>
                        // Split the ACK into fields.
                        String[] parts = response.split(":");
                        int ackSeq = Integer.parseInt(parts[2]);
                        int ackFrame = Integer.parseInt(parts[3]);

                        // A valid ACK for a frame we had not yet marked as acknowledged.
                        if (ackFrame >= 1 && ackFrame <= totalFrames && !acked[ackFrame]) {
                            // Mark this one frame as acknowledged.
                            acked[ackFrame] = true;
                            System.out.println("\n[ACK RECEIVED] Frame " + ackFrame + " (Seq No: " + ackSeq + ")ACKNOWLEDGED individually.");

                            // Slide sender base if the base frame itself is acknowledged
                            // The oldest frame was acknowledged: slide the window past all consecutive acknowledged frames.
                            if (ackFrame == base) {
                                int oldBase = base;
                                // Move base forward over every acknowledged frame.
                                while (base <= totalFrames && acked[base]) {
                                    base++;
                                }
                                int winEnd = Math.min(base + windowSize - 1, totalFrames);
                                System.out.println(">>> Window SLID: Base " + oldBase + " -> " + base + " | Window: ["
+ base + " to " + winEnd + "]\n");
                            }
                        }
                    }
                // No ACK in 100 ms: that is fine, just go round the loop again.
                } catch (SocketTimeoutException e) {
                    // Non-blocking loop iteration to continuously check timeouts & handle new frames
                }
            }

            // Finished transmission
            // All frames acknowledged: tell the server we are finished.
            out.println("END");

            System.out.println("\n=================================================");
            System.out.println("All " + totalFrames + " frames transmitted and individually acknowledged successfully.");
            System.out.println("=================================================");

            // Close the TCP connection.
            socket.close();
            sc.close();

        // Server is not running.
        } catch (ConnectException e) {
            System.out.println("\nCould not connect to server.");
            System.out.println("Make sure Server_SR is running first on port " + PORT + ".");
        // Any other error.
        } catch (Exception e) {
            System.out.println("Client Error: " + e.getMessage());
            e.printStackTrace();

        }
    }
}
