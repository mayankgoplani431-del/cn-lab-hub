// Experiment 13: UDP Socket Programming for File Transfer
//
// Problem Statement:
// To implement client-server communication using UDP sockets to transfer text, script, audio, and video files.
// File: ServerUDP.java
//
// BEGINNER NOTES:
// UDP file transfer SERVER. UDP = no connection, no guaranteed delivery, no ordering, so the program itself
// adds ACKs, chunk numbers and retransmission (Stop-and-Wait). Packet format: [4 bytes chunk number][2 bytes length][data].
// Messages: REQ:FILE:<name> (client) -> RESP:FOUND:... (server) -> ACK:READY -> data chunks / ACK:<n> -> END:... / ACK:END.
// Run order: 1) put a file (e.g. sample_text.txt) in the folder you start the server from  2) start ServerUDP FIRST
// 3) start ClientUDP in a second window (press Enter twice for default IP 127.0.0.1 and port 9876).

// Input/output classes (files, IOException).
import java.io.*;
// Networking classes: DatagramSocket and DatagramPacket are the UDP classes.
import java.net.*;
// ByteBuffer lets us pack numbers (chunk number, length) into raw bytes.
import java.nio.ByteBuffer;
// Utility class (not essential).
import java.util.Arrays;

/**
 * ServerUDP: UDP Berkeley Socket File Transfer Server
 * Handles file requests for Script, Text, Audio, and Video files.
 * Implements Stop-and-Wait reliability over UDP datagrams.
 */
// UDP file server. UDP is connectionless and gives no delivery guarantee, so this program adds its own reliability (Stop-and-Wait ACKs).
public class ServerUDP {

    // UDP port the server listens on. The client must send to this port.
    private static final int PORT = 9876;
    // The file is cut into pieces of 1024 bytes; each piece travels in one UDP packet (datagram).
    private static final int CHUNK_SIZE = 1024; // 1 KB payload per UDP packet
    // How long to wait for an ACK before sending the same chunk again.
    private static final int TIMEOUT_MS = 1500;  // 1.5s timeout for ACK retransmission

    // Give up on a chunk after this many failed attempts.
    private static final int MAX_RETRIES = 5;

    // Program starts here.
    public static void main(String[] args) {

System.out.println("===============================================================");
        System.out.println("       UDP BERKELEY SOCKET FILE TRANSFER SERVER");
        System.out.println("         (Supports: Script, Text, Audio, Video)               ");

System.out.println("===============================================================");
        // Banner text showing what the server supports.
        System.out.println("Server listening on UDP Port: " + PORT);
        System.out.println("Supported Categories:");
        System.out.println("  1. SCRIPT : .py, .sh, .js, .bat, .rb, .pl");
        System.out.println("  2. TEXT   : .txt, .csv, .md, .log, .json, .xml, .html");
        System.out.println("  3. AUDIO  : .wav, .mp3, .aac, .flac, .ogg, .m4a");
        System.out.println("  4. VIDEO  : .mp4, .mkv, .avi, .mov, .wmv, .flv, .webm");

System.out.println("===============================================================\n"
);

        // Create a UDP socket bound to PORT. No connection/handshake exists in UDP, the socket simply receives datagrams.
        try (DatagramSocket socket = new DatagramSocket(PORT)) {
            // Memory area into which incoming request packets are copied.
            byte[] receiveBuffer = new byte[4096];

            // Server runs forever, serving one request after another.
            while (true) {
                System.out.println(">> Waiting for file request from client...");
                // A packet object that will hold the incoming request.
                DatagramPacket requestPacket = new DatagramPacket(receiveBuffer, receiveBuffer.length);
                // BLOCKS until a UDP datagram arrives from some client.
                socket.receive(requestPacket);

                // Who sent it: the client's IP address and port. We need these to reply (UDP has no connection that remembers them).
                InetAddress clientAddress = requestPacket.getAddress();
                int clientPort = requestPacket.getPort();
                // Convert the received bytes to text, e.g. 'REQ:FILE:sample_text.txt'.
                String requestMsg = new String(requestPacket.getData(), 0, requestPacket.getLength()).trim();

                System.out.println("\n[REQUEST RECEIVED] from " + clientAddress.getHostAddress() + ":" +
clientPort);
                System.out.println("Message: \"" + requestMsg + "\"");

                // Client says goodbye: nothing to do, wait for the next request.
                if (requestMsg.equalsIgnoreCase("EXIT") || requestMsg.equalsIgnoreCase("STOP")) {
                    System.out.println("Client notified termination.");
                    continue;
                }

                // A file request has the form REQ:FILE:<filename>.
                if (requestMsg.startsWith("REQ:FILE:")) {
                    // Cut off the first 9 characters ('REQ:FILE:') to get the file name.
                    String requestedFile = requestMsg.substring(9).trim();
                    // Look up the file and send it to the client.
                    handleFileTransfer(socket, clientAddress, clientPort, requestedFile);
                } else {
                    // Anything else is an invalid request.
                    sendString(socket, clientAddress, clientPort, "RESP:INVALID_REQUEST");

                }
            }
        // Print any server error.
        } catch (Exception e) {
            System.err.println("Server Error: " + e.getMessage());
            e.printStackTrace();
        }
    }

    /**
     * Handles file lookup, categorization, and reliable UDP transmission.
     */
    // Looks for the file and sends it, one chunk at a time, waiting for an ACK for each chunk (Stop-and-Wait).
    private static void handleFileTransfer(DatagramSocket socket, InetAddress clientAddr, int clientPort, String
fileName) {
        // Java File object for the requested file (searched in the server's current folder).
        File file = new File(fileName);

        // File missing: tell the client RESP:NOT_FOUND.
        if (!file.exists() || file.isDirectory()) {
            System.out.println("[ERROR] File '" + fileName + "' not found on server.");
            sendString(socket, clientAddr, clientPort, "RESP:NOT_FOUND");
            return;
        }

        // Work out the file type (SCRIPT, TEXT, AUDIO or VIDEO) from its extension.
        String category = getFileCategory(fileName);
        // Total size of the file in bytes.
        long fileSize = file.length();
        // How many 1024-byte chunks are needed (rounded up).
        int totalChunks = (int) Math.ceil((double) fileSize / CHUNK_SIZE);
        if (totalChunks == 0) totalChunks = 1;

        System.out.println("---------------------------------------------------------------");
        System.out.println("File Identified      : " + fileName);
        System.out.println("File Category        : [" + category + "]");
        System.out.println("File Size            : " + fileSize + " bytes (" + formatBytes(fileSize) + ")");
        System.out.println("Total UDP Chunks     : " + totalChunks + " chunks (" + CHUNK_SIZE + "bytes/chunk)");
        System.out.println("---------------------------------------------------------------");

        // Send metadata response: RESP:FOUND:<CATEGORY>:<FILE_SIZE>:<TOTAL_CHUNKS>:<FILE_NAME>
        // Metadata message so the client knows what is coming: RESP:FOUND:<category>:<size>:<chunks>:<name>.
        String metaResponse = "RESP:FOUND:" + category + ":" + fileSize + ":" + totalChunks + ":" +
file.getName();
        // Send the metadata to the client as one UDP datagram.
        sendString(socket, clientAddr, clientPort, metaResponse);

        // Wait for client readiness ACK:READY
        // Wait up to 3 s for the client to answer ACK:READY. If it never does, cancel.
        if (!waitForAck(socket, "ACK:READY", 3000)) {
            System.out.println("[ABORTED] Client did not respond with ACK:READY. Cancelling transfer.\n");
            return;
        }

        System.out.println("Client ready. Starting reliable datagram stream...");

        // Open the file for reading (closed automatically).
        try (FileInputStream fis = new FileInputStream(file)) {
            // Holds one chunk read from disk.
            byte[] fileBuffer = new byte[CHUNK_SIZE];
            int bytesRead;
            int chunkIndex = 0;
            long totalBytesSent = 0;

            // Read the next chunk from the file; -1 means end of file.
            while ((bytesRead = fis.read(fileBuffer)) != -1) {
                // Packet structure: [4 bytes chunkIndex] + [2 bytes dataLength] + [N bytes data]
                // Build the packet: a 6-byte header (4 bytes chunk number + 2 bytes data length) followed by the data.
                ByteBuffer packetBuffer = ByteBuffer.allocate(6 + bytesRead);
                packetBuffer.putInt(chunkIndex);
                packetBuffer.putShort((short) bytesRead);
                packetBuffer.put(fileBuffer, 0, bytesRead);

                // Convert the ByteBuffer to a plain byte array.
                byte[] packetData = packetBuffer.array();
                // Wrap it in a UDP datagram addressed to the client's IP and port.
                DatagramPacket dataPacket = new DatagramPacket(packetData, packetData.length, clientAddr,
clientPort);

                // Stop-and-Wait ARQ: Send and wait for ACK:<chunkIndex>
                // Stop-and-Wait: send the chunk and wait for ACK:<chunkNumber>. If no ACK arrives, send it again.
                boolean ackReceived = false;
                int retries = 0;

                // Retry loop (up to MAX_RETRIES times).
                while (!ackReceived && retries < MAX_RETRIES) {
                    // SEND the UDP datagram.
                    socket.send(dataPacket);
                    // The ACK text we are waiting for, e.g. 'ACK:0'.
                    String expectedAck = "ACK:" + chunkIndex;
                    // Wait up to TIMEOUT_MS for that ACK.
                    ackReceived = waitForAck(socket, expectedAck, TIMEOUT_MS);

                    // No ACK in time: count a retry and the loop sends the same chunk again.
                    if (!ackReceived) {
                        retries++;
                        System.out.println("  [TIMEOUT] Retrying chunk " + chunkIndex + " (Attempt " + (retries + 1)
+ "/" + MAX_RETRIES + ")...");
                    }
                }

                if (!ackReceived) {
                    System.err.println("[FAILED] Maximum retries exceeded for chunk " + chunkIndex + ". Aborting transfer.");
                    return;
                }

                // Chunk was acknowledged: update the counters.
                totalBytesSent += bytesRead;
                chunkIndex++;

                // Progress indicator
                // Progress display.
                int percent = (int) ((totalBytesSent * 100) / fileSize);
                System.out.printf("\r  -> Progress: %3d%% | Chunk [%d/%d] | %d/%d bytes sent",
                        percent, chunkIndex, totalChunks, totalBytesSent, fileSize);
            }

            System.out.println("\nAll " + totalChunks + " chunks sent successfully. Sending END marker...");

            // Send END marker
            // After the last chunk send an END marker so the client knows the file is complete.
            String endMsg = "END:" + category + ":" + file.getName() + ":" + totalChunks;
            // Send END until the client answers ACK:END (or retries run out).
            boolean endAck = false;
            int endRetries = 0;
            while (!endAck && endRetries < MAX_RETRIES) {
                sendString(socket, clientAddr, clientPort, endMsg);
                endAck = waitForAck(socket, "ACK:END", TIMEOUT_MS);
                if (!endAck) endRetries++;
            }

            System.out.println("[COMPLETED] " + category + " file '" + fileName + "' transferred successfully!\n");

        } catch (Exception e) {
            System.err.println("File Transfer Error: " + e.getMessage());
        }
    }

    /**
     * Categorizes files into SCRIPT, TEXT, AUDIO, VIDEO based on extension.
     */
    // Helper: decides SCRIPT / TEXT / AUDIO / VIDEO / OTHER from the file extension.
    public static String getFileCategory(String fileName) {
        // Lower-case so extensions match in any case.
        String lower = fileName.toLowerCase().trim();

        // 1. Script files
        if (lower.endsWith(".py") || lower.endsWith(".sh") || lower.endsWith(".js") ||
            lower.endsWith(".bat") || lower.endsWith(".rb") || lower.endsWith(".pl") ||
            lower.endsWith(".php") || lower.endsWith(".ps1") || lower.endsWith(".cmd")) {
            return "SCRIPT";
        }

        // 2. Text / Document files
        if (lower.endsWith(".txt") || lower.endsWith(".csv") || lower.endsWith(".md") ||
            lower.endsWith(".log") || lower.endsWith(".json") || lower.endsWith(".xml") ||
            lower.endsWith(".html") || lower.endsWith(".htm") || lower.endsWith(".rtf") ||
            lower.endsWith(".tsv") || lower.endsWith(".pdf") || lower.endsWith(".docx")) {
            return "TEXT";

        }

        // 3. Audio files
        if (lower.endsWith(".wav") || lower.endsWith(".mp3") || lower.endsWith(".aac") ||
            lower.endsWith(".flac") || lower.endsWith(".ogg") || lower.endsWith(".m4a") ||
            lower.endsWith(".wma")) {
            return "AUDIO";
        }

        // 4. Video files
        if (lower.endsWith(".mp4") || lower.endsWith(".mkv") || lower.endsWith(".avi") ||
            lower.endsWith(".mov") || lower.endsWith(".wmv") || lower.endsWith(".flv") ||
            lower.endsWith(".webm") || lower.endsWith(".3gp") || lower.endsWith(".m4v")) {
            return "VIDEO";
        }

        return "OTHER";
    }

    // Helper: sends a text message to the given address and port as one UDP datagram.
    private static void sendString(DatagramSocket socket, InetAddress addr, int port, String msg) {
        try {
            // Convert the text to bytes.
            byte[] data = msg.getBytes();
            // Build the datagram with destination address and port.
            DatagramPacket packet = new DatagramPacket(data, data.length, addr, port);
            // Send it.
            socket.send(packet);
        } catch (IOException e) {
            System.err.println("Send Error: " + e.getMessage());
        }
    }

    // Helper: waits up to timeoutMs for a datagram whose text equals expectedAck. Returns true if it arrived, false on timeout.
    private static boolean waitForAck(DatagramSocket socket, String expectedAck, int timeoutMs) {
        byte[] buffer = new byte[256];
        DatagramPacket packet = new DatagramPacket(buffer, buffer.length);
        try {
            // receive() will now give up after timeoutMs milliseconds.
            socket.setSoTimeout(timeoutMs);
            while (true) {
                // Wait for a datagram.
                socket.receive(packet);
                String msg = new String(packet.getData(), 0, packet.getLength()).trim();
                // It is the ACK we wanted: success. Other messages are ignored.
                if (msg.equals(expectedAck)) {
                    socket.setSoTimeout(0); // reset to infinite
                    return true;
                }
            }
        // Timeout: the ACK did not come.
        } catch (SocketTimeoutException e) {
            try { socket.setSoTimeout(0); } catch (Exception ignored) {}
            return false;

        } catch (Exception e) {
            try { socket.setSoTimeout(0); } catch (Exception ignored) {}
            return false;
        }
    }

    // Helper: converts a byte count into KB / MB text.
    private static String formatBytes(long bytes) {
        if (bytes < 1024) return bytes + " B";
        int exp = (int) (Math.log(bytes) / Math.log(1024));
        char unit = "KMGTPE".charAt(exp - 1);
        return String.format("%.2f %sB", bytes / Math.pow(1024, exp), unit);
    }
}
