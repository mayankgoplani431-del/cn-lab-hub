// Experiment 6: Go-Back-N Sliding Window Protocol
//
// Problem Statement:
// Write a program to simulate the Go-Back-N mode of the Sliding Window Protocol in peer-to-peer mode and
// demonstrate the captured packet traces using Wireshark.
// File: Client_GBN.java
//
// BEGINNER NOTES:
// This is the Go-Back-N SENDER. It sends a window of frames at once and slides the window as ACKs arrive.
// On timeout it goes back to the oldest unacknowledged frame and resends everything from there.
// Run order: start Server_GBN FIRST, then run this Client_GBN. Enter m (e.g. 3) and total frames (e.g. 10).

// Input/output classes.
import java.io.*;
// Networking classes (Socket, SocketTimeoutException).
import java.net.*;
// Scanner for keyboard input.
import java.util.*;

// The GBN sender.
public class Client_GBN {

    public static void main(String[] args) {

        // Server address: 127.0.0.1 = this same PC.
        final String SERVER_IP = "127.0.0.1";
        // Server TCP port.
        final int PORT = 5000;
        // How long to wait for an ACK before going back (ms).
        final int TIMEOUT = 2000; // Timer timeout in ms

        // Reads keyboard input.
        Scanner sc = new Scanner(System.in);

        try {
            System.out.println("=================================================");
            System.out.println("          GO-BACK-N (GBN) ARQ CLIENT");
            System.out.println("=================================================");

            System.out.print("Enter number of sequence bits (m): ");
            // Ask the user for m, the number of sequence-number bits.
            int m = sc.nextInt();

            // m = 0 gives window size 0 so nothing could ever be sent: explain and quit.
            if (m <= 0) {
                System.out.println("\n-------------------------------------------------");
                System.out.println("Sequence Bits (m)      : " + m);
                System.out.println("Sender Window Size (N) : 0 [Formula: 2^m - 1]");
                System.out.println("-------------------------------------------------");
                System.out.println("\n[ERROR] Window size is 0 (or non-positive).");
                System.out.println("In Go-Back-N ARQ, Sender Window Size N = 2^m - 1.");
                System.out.println("When m = 0, Window Size = 2^0 - 1 = 0.");
                System.out.println("With a window size of 0, no frames can be loaded into the sender window or transmitted.");
                System.out.println("Transmission aborted.");
                sc.close();
                return;
            }

            // Dynamic calculation of sequence space and window size
            // Number of different sequence numbers = 2^m.
            int seqSpace = 1 << m;          // 2^m
            // GBN window size N = 2^m - 1: how many frames may be outstanding at once.
            int windowSize = seqSpace - 1;  // 2^m - 1

            System.out.println("\n-------------------------------------------------");
            System.out.println("Sequence Bits (m)      : " + m);
            System.out.println("Sequence Number Space  : 0 to " + (seqSpace - 1) + " (Total " + seqSpace + ")");
            System.out.println("Sender Window Size (N) : " + windowSize + " [Formula: 2^m - 1]");
            System.out.println("-------------------------------------------------");

            // Safety check for an empty window.
            if (windowSize <= 0) {
                System.out.println("\n[ERROR] Sender Window Size is 0. Cannot transmit frames with window size 0.");
                System.out.println("Transmission aborted.");
                sc.close();
                return;
            }

            System.out.print("\nEnter total number of frames to transmit: ");
            // Ask how many frames to send in total.
            int totalFrames = sc.nextInt();

            // Must send at least one frame.
            if (totalFrames <= 0) {
                System.out.println("\n[ERROR] Total number of frames must be greater than 0. Transmission aborted.");
                sc.close();
                return;
            }

            System.out.println("\nConnecting to server at " + SERVER_IP + ":" + PORT + "...");
            // Connect to the server over TCP (3-way handshake).
            Socket socket = new Socket(SERVER_IP, PORT);
            // Reads will throw SocketTimeoutException after TIMEOUT ms: this is our retransmission timer.
            socket.setSoTimeout(TIMEOUT);

            System.out.println("Connected to server successfully!\n");

            // 'in' reads ACKs from the server.
            BufferedReader in = new BufferedReader(new InputStreamReader(socket.getInputStream()));
            // 'out' sends frames to the server.
            PrintWriter out = new PrintWriter(socket.getOutputStream(), true);

            // Send configuration handshake to server
            // Tell the server the settings (m and number of frames) before sending data.
            out.println("GBN:CONFIG:" + m + ":" + totalFrames);

            // 'base' = oldest frame not yet acknowledged (left edge of the window).
            int base = 1;        // First unacknowledged frame index (1-based)
            // Next frame number to send (right edge of the used window).
            int nextSeqNum = 1;  // Next frame index to send (1-based)

            // Keep going until every frame has been acknowledged.
            while (base <= totalFrames) {

                // Send all frames within the current sender window
                // Send frames back-to-back as long as the window has room (no waiting for ACKs).
                while (nextSeqNum < base + windowSize && nextSeqNum <= totalFrames) {
                    // Sequence number placed in the frame = (frame number - 1) mod 2^m.
                    int seqNo = (nextSeqNum - 1) % seqSpace;

                    // Frame text: GBN:FRAME:<frameNo>:<seqNo>.
                    String frameMsg = "GBN:FRAME:" + nextSeqNum + ":" + seqNo;

                    System.out.println("[SENDER] Sending Frame " + nextSeqNum + " (Seq No: " + seqNo + ")");
                    // Send the frame.
                    out.println(frameMsg);

                    // Move the right edge of the window.
                    nextSeqNum++;
                    // Small gap between frames so the output/trace is readable.
                    Thread.sleep(200); // Small transmission delay
                }

                // Display current window status
                // Work out the window range to display.
                int currentWindowEnd = Math.min(base + windowSize - 1, totalFrames);
                System.out.println(">>> Current Window: [" + base + " to " + currentWindowEnd + "] | Base: " +
base + " | Next to Send: " + nextSeqNum);
                System.out.println(">>> Waiting for ACK for Base Frame " + base + "...");

                // Wait for ACK from server
                // Wait for an ACK for the base frame.
                try {
                    // Blocks until an ACK arrives or the timeout expires.
                    String response = in.readLine();

                    // An ACK arrived: GBN:ACK:<nextExpectedSeq>:<lastAckedFrame>.
                    if (response != null && response.startsWith("GBN:ACK:")) {
                        // Response format: GBN:ACK:<nextExpectedSeq>:<lastAckedFrame>
                        // Split ACK text into fields.
                        String[] parts = response.split(":");
                        int nextExpectedSeq = Integer.parseInt(parts[2]);
                        int lastAckedFrame = Integer.parseInt(parts[3]);

                        System.out.println("\n[ACK RECEIVED] " + response);
                        System.out.println("--> Cumulative ACK up to Frame " + lastAckedFrame + " (Next Expected Seq: " + nextExpectedSeq + ")");

                        // Cumulative ACK acknowledges ALL frames up to lastAckedFrame.
                        if (lastAckedFrame >= base) {
                            int oldBase = base;
                            // Slide the window forward past the acknowledged frames.
                            base = lastAckedFrame + 1; // Slide window past all acknowledged frames
                            System.out.println(">>> Window SLID from Base " + oldBase + " -> " + base + "\n");
                        }
                    }

                // TIMEOUT: no ACK came. Go-Back-N resends from the base frame.
                } catch (SocketTimeoutException e) {
                    // Timeout occurred for the base frame -> Go Back to base and retransmit
                    System.out.println("\n!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!");
                    System.out.println("               TIMER TIMEOUT!");
                    System.out.println("ACK for Base Frame " + base + " not received within " + TIMEOUT + " ms.");
                    System.out.println("Retransmitting ALL frames in window starting from Frame " + base + " to " +
(nextSeqNum - 1) + " (Go-Back-N)...");
                    System.out.println("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");

                    // Go Back to base
                    // Go back: restart sending from the oldest unacknowledged frame.
                    nextSeqNum = base;
                }
            }

            // All frames transmitted and acknowledged
            // All frames acknowledged: tell the server we are done.
            out.println("END");

            System.out.println("\n=================================================");
            System.out.println("All " + totalFrames + " frames transmitted and acknowledged successfully.");
            System.out.println("=================================================");

            // Close the TCP connection.
            socket.close();
            sc.close();

        // Server is not running.
        } catch (ConnectException e) {
            System.out.println("\nCould not connect to server.");
            System.out.println("Make sure Server_GBN is running first on port " + PORT + ".");
        // Any other error.
        } catch (Exception e) {
            System.out.println("Client Error: " + e.getMessage());
            e.printStackTrace();
        }
    }
}
