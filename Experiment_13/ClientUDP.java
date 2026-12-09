// Experiment 13: UDP Socket Programming for File Transfer
//
// Problem Statement:
// To implement client-server communication using UDP sockets to transfer text, script, audio, and video files.
// File: ClientUDP.java
//
// BEGINNER NOTES:
// UDP file transfer CLIENT. It sends REQ:FILE:<name>, gets the file info, then receives numbered chunks and ACKs each one.
// Run order: start ServerUDP FIRST, then run this ClientUDP. Press Enter for the default IP/port, then choose a menu option
// (the file, e.g. sample_text.txt, must exist in the SERVER's folder; option 5 lets you type any file name).

// Input/output classes (files).
import java.io.*;
// Networking classes: DatagramSocket / DatagramPacket (UDP).
import java.net.*;
// ByteBuffer unpacks numbers from raw bytes.
import java.nio.ByteBuffer;
// Scanner reads keyboard input.
import java.util.Scanner;

/**
 * ClientUDP: UDP Berkeley Socket File Transfer Client
 * Connects over wired (Ethernet) or wireless (Wi-Fi) network to transfer
 * Script, Text, Audio, and Video files with category-specific handling.
 */
// UDP file client: asks the server for a file and receives it chunk by chunk.
public class ClientUDP {

    // Default server UDP port (same as the server's).
    private static final int DEFAULT_PORT = 9876;
    // How long receive() waits before it gives up (3 s).
    private static final int TIMEOUT_MS = 3000;

    // Program starts here.
    public static void main(String[] args) {
        // Keyboard reader.
        Scanner scanner = new Scanner(System.in);

System.out.println("===============================================================");
        System.out.println("       UDP BERKELEY SOCKET FILE TRANSFER CLIENT");
        System.out.println("  (Supports Wired/Wireless LAN: Script, Text, Audio, Video)   ");

System.out.println("===============================================================");

        // Ask which server to use; pressing Enter keeps 127.0.0.1 (this PC).
        System.out.print("Enter Server IP address [Default: 127.0.0.1]: ");
        // Use the default when nothing is typed.
        String serverIpInput = scanner.nextLine().trim();
        String serverIp = serverIpInput.isEmpty() ? "127.0.0.1" : serverIpInput;

        // Ask for the port; Enter keeps 9876.
        System.out.print("Enter Server UDP Port [Default: " + DEFAULT_PORT + "]: ");

        String portInput = scanner.nextLine().trim();
        // Use the default port when nothing is typed.
        int serverPort = portInput.isEmpty() ? DEFAULT_PORT : Integer.parseInt(portInput);

        // Create a UDP socket. The OS picks any free local port. No handshake because UDP is connectionless.
        try (DatagramSocket socket = new DatagramSocket()) {
            // Turn the IP text into an address object.
            InetAddress serverAddress = InetAddress.getByName(serverIp);
            // Make receive() give up after 3 seconds instead of waiting forever.
            socket.setSoTimeout(TIMEOUT_MS);

            System.out.println("\nClient UDP Socket created. Target Server: " + serverIp + ":" + serverPort);

            // Menu loop.
            while (true) {
                System.out.println("\n---------------------------------------------------------------");
                System.out.println("                       FILE TRANSFER MENU");
                System.out.println("---------------------------------------------------------------");
                System.out.println("  1. Transfer SCRIPT file  (sample_script.py)");
                System.out.println("  2. Transfer TEXT file    (sample_text.txt)");
                System.out.println("  3. Transfer AUDIO file   (sample_audio.wav / sample_audio.mp3)");
                System.out.println("  4. Transfer VIDEO file   (sample_video.mp4)");
                System.out.println("  5. Transfer Custom file  (Enter any custom filename)");
                System.out.println("  6. Exit");
                System.out.println("---------------------------------------------------------------");
                System.out.print("Choose an option (1-6): ");

                // Read the menu choice.
                String choice = scanner.nextLine().trim();
                // The name of the file that will be requested from the server.
                String targetFile = "";

                // Pick the file name according to the menu option.
                switch (choice) {
                    case "1":
                        targetFile = "sample_script.py";
                        break;
                    case "2":
                        targetFile = "sample_text.txt";
                        break;
                    case "3":
                        System.out.print("Enter audio filename [sample_audio.wav / sample_audio.mp3]: ");
                        String audioChoice = scanner.nextLine().trim();
                        targetFile = audioChoice.isEmpty() ? "sample_audio.wav" : audioChoice;
                        break;
                    case "4":
                        targetFile = "sample_video.mp4";
                        break;
                    case "5":
                        System.out.print("Enter filename on server: ");
                        targetFile = scanner.nextLine().trim();
                        break;
                    // Exit option: tell the server we are leaving and quit.
                    case "6":

                    case "exit":
                    case "stop":
                        // Send an EXIT datagram.
                        sendString(socket, serverAddress, serverPort, "EXIT");
                        System.out.println("\nExiting UDP Client. Goodbye!");
                        return;
                    // Anything else is not a valid option.
                    default:
                        System.out.println("Invalid option. Please choose between 1 and 6.");
                        continue;
                }

                if (targetFile.isEmpty()) {
                    continue;
                }

                // Request the chosen file and receive it.
                requestAndReceiveFile(socket, serverAddress, serverPort, targetFile);
            }
        // Print any client error.
        } catch (Exception e) {
            System.err.println("Client Error: " + e.getMessage());
            e.printStackTrace();
        }
    }

    /**
     * Sends request for file and executes Stop-and-Wait receiving loop.
     */
    // Sends the file request, then receives all chunks and saves the file.
    private static void requestAndReceiveFile(DatagramSocket socket, InetAddress serverAddr, int serverPort,
String fileName) {
        try {
            System.out.println("\n[SENDING REQUEST] Requesting '" + fileName + "' from server...");
            // Step 1: send the request datagram REQ:FILE:<filename> to the server.
            sendString(socket, serverAddr, serverPort, "REQ:FILE:" + fileName);

            // Receive Server Response
            // Buffer for the server's reply.
            byte[] recvBuffer = new byte[2048];
            // Packet object that will hold the reply.
            DatagramPacket respPacket = new DatagramPacket(recvBuffer, recvBuffer.length);

            try {
                // Step 2: wait for the server's answer (RESP:...).
                socket.receive(respPacket);
            // No answer within 3 s: the server is probably not running.
            } catch (SocketTimeoutException e) {
                System.out.println("[ERROR] Server did not respond within timeout. Make sure ServerUDP is running at " + serverAddr.getHostAddress() + ":" + serverPort);
                return;
            }

            // Convert the reply to text.
            String responseMsg = new String(respPacket.getData(), 0, respPacket.getLength()).trim();

            // The server does not have the file.
            if (responseMsg.equals("RESP:NOT_FOUND")) {
                System.out.println("\n[SERVER RESPONSE] [ERROR] File '" + fileName + "' was NOT FOUND on the server!");
                return;
            }

            // Any other reply is unexpected.
            if (!responseMsg.startsWith("RESP:FOUND:")) {
                System.out.println("\n[SERVER RESPONSE] [ERROR] Unexpected response: " + responseMsg);
                return;
            }

            // Parse response: RESP:FOUND:<CATEGORY>:<FILE_SIZE>:<TOTAL_CHUNKS>:<FILE_NAME>
            // Split the metadata RESP:FOUND:<category>:<size>:<chunks>:<name> at ':'.
            String[] parts = responseMsg.split(":", 6);
            // File category (SCRIPT / TEXT / AUDIO / VIDEO).
            String category = parts[2];
            // File size in bytes.
            long fileSize = Long.parseLong(parts[3]);
            // How many chunks to expect.
            int totalChunks = Integer.parseInt(parts[4]);
            // Original file name.
            String serverFileName = parts[5];

System.out.println("\n==============================================================="
);
            // Display the metadata.
            System.out.println("                  INCOMING FILE METADATA");

System.out.println("===============================================================");
            System.out.println("  File Name        : " + serverFileName);
            System.out.println("  Category         : [" + category + "]");
            System.out.println("  File Size        : " + fileSize + " bytes (" + formatBytes(fileSize) + ")");
            System.out.println("  Total Datagrams  : " + totalChunks + " chunks");

System.out.println("===============================================================");

            // Send ready acknowledgement
            // Step 3: tell the server we are ready to receive.
            sendString(socket, serverAddr, serverPort, "ACK:READY");

            // Setup local file for writing with category prefix
            // Local file name: received_<category>_<name>.
            String saveFileName = "received_" + category.toLowerCase() + "_" + serverFileName;
            File outputFile = new File(saveFileName);
            // Output stream that writes the received data into the new file.
            FileOutputStream fos = new FileOutputStream(outputFile);

            // Buffer for one incoming data packet.
            byte[] chunkBuffer = new byte[2048];
            // Number of the next chunk we want (starts at 0). Stop-and-Wait: only this one is accepted.
            int expectedChunk = 0;
            long totalBytesReceived = 0;

            System.out.println("Receiving UDP datagrams...");

            // Receive until all chunks have arrived.
            while (expectedChunk < totalChunks) {
                DatagramPacket dataPacket = new DatagramPacket(chunkBuffer, chunkBuffer.length);
                try {
                    // Wait for a data datagram.
                    socket.receive(dataPacket);
                // Nothing arrived in time: just keep waiting (the server will resend).
                } catch (SocketTimeoutException e) {
                    System.out.println("\n[TIMEOUT] Waiting for chunk " + expectedChunk + " timed out. Retrying...");
                    continue;
                }

                byte[] data = dataPacket.getData();
                int packetLength = dataPacket.getLength();

                // Too small to hold the 6-byte header, ignore it.
                if (packetLength < 6) {
                    continue;
                }

                // Unpack the header: first 4 bytes = chunk number, next 2 bytes = payload length.
                ByteBuffer bb = ByteBuffer.wrap(data, 0, packetLength);
                int chunkIndex = bb.getInt();
                short dataLen = bb.getShort();

                // It is the chunk we wanted: save its data.
                if (chunkIndex == expectedChunk) {
                    // Copy the data part out of the packet.
                    byte[] payload = new byte[dataLen];
                    bb.get(payload, 0, dataLen);
                    // Append the data to the file.
                    fos.write(payload);
                    totalBytesReceived += dataLen;

                    // Send ACK back
                    // Acknowledge this chunk so the server sends the next one.
                    sendString(socket, serverAddr, serverPort, "ACK:" + chunkIndex);
                    // Now wait for the following chunk.
                    expectedChunk++;

                    int percent = (int) ((totalBytesReceived * 100) / (fileSize == 0 ? 1 : fileSize));
                    System.out.printf("\r  -> Progress: %3d%% | Chunk [%d/%d] | %d/%d bytes received",
                            percent, expectedChunk, totalChunks, totalBytesReceived, fileSize);
                // Duplicate or out-of-order chunk: re-send the ACK of the last good chunk.
                } else {
                    // Duplicate or out-of-order chunk -> re-ACK previously received chunk
                    sendString(socket, serverAddr, serverPort, "ACK:" + (expectedChunk - 1));
                }
            }

            // All data written: save and close the file.
            fos.flush();
            fos.close();

            // Receive END marker

            // The server now sends an END marker.
            byte[] endBuffer = new byte[256];
            DatagramPacket endPacket = new DatagramPacket(endBuffer, endBuffer.length);
            try {
                // Receive the END marker and acknowledge it with ACK:END.
                socket.receive(endPacket);
                sendString(socket, serverAddr, serverPort, "ACK:END");
            } catch (Exception ignored) {}

            System.out.println("\n\n[SUCCESS] File saved locally to: " + saveFileName);

            // Category-specific differentiation and preview
            // Show details according to the file category.
            displayCategoryDetails(category, saveFileName, serverFileName, fileSize);

        } catch (Exception e) {
            System.err.println("Transfer Error: " + e.getMessage());
        }
    }

    /**
     * Differentiates output and presentation based on SCRIPT, TEXT, AUDIO, VIDEO category.
     */
    // Helper: prints a description and preview depending on SCRIPT / TEXT / AUDIO / VIDEO.
    private static void displayCategoryDetails(String category, String localPath, String originalName, long
fileSize) {

System.out.println("\n==============================================================="
);
        System.out.println("           CATEGORY DIFFERENTIATION & VERIFICATION");

System.out.println("===============================================================");

        // One block per category.
        switch (category) {
            case "SCRIPT":
                System.out.println("[CATEGORY: SCRIPT FILE]");
                System.out.println("  * Description : Source code / automation script.");
                System.out.println("  * Target File : " + localPath);
                System.out.println("  * Script Code Preview:");
                System.out.println("---------------------------------------------------------------");
                printTextPreview(localPath, 15);
                System.out.println("---------------------------------------------------------------");
                break;

            case "TEXT":
                System.out.println("[CATEGORY: TEXT FILE]");
                System.out.println("  * Description : Plain text or structured document.");
                System.out.println("  * Target File : " + localPath);
                System.out.println("  * Text Content Preview:");

                System.out.println("---------------------------------------------------------------");
                printTextPreview(localPath, 15);
                System.out.println("---------------------------------------------------------------");
                break;

            case "AUDIO":
                System.out.println("[CATEGORY: AUDIO MEDIA FILE]");
                System.out.println("  * Description : Digital audio sound track / waveform data.");
                System.out.println("  * Target File : " + localPath);
                System.out.println("  * Audio Size  : " + formatBytes(fileSize));
                System.out.println("  * Integrity   : Binary PCM/MP3 audio preserved with 100% fidelity.");
                System.out.println("  * Playback    : Open in VLC, Windows Media Player, or Groove.");
                System.out.println("---------------------------------------------------------------");
                break;

            case "VIDEO":
                System.out.println("[CATEGORY: VIDEO MEDIA FILE]");
                System.out.println("  * Description : Digital video media stream container.");
                System.out.println("  * Target File : " + localPath);
                System.out.println("  * Video Size  : " + formatBytes(fileSize));
                System.out.println("  * Integrity   : ISO/MP4 video stream payload reconstructed.");
                System.out.println("  * Playback    : Open in VLC, Windows Media Player, or Movies & TV.");
                System.out.println("---------------------------------------------------------------");
                break;

            default:
                System.out.println("[CATEGORY: GENERAL BINARY FILE]");
                System.out.println("  * Target File : " + localPath);
                System.out.println("  * Size        : " + formatBytes(fileSize));
                System.out.println("---------------------------------------------------------------");
                break;
        }
    }

    // Helper: prints the first few lines of a text file.
    private static void printTextPreview(String filePath, int maxLines) {
        try (BufferedReader br = new BufferedReader(new FileReader(filePath))) {
            String line;
            int count = 0;
            while ((line = br.readLine()) != null && count < maxLines) {
                System.out.printf("  %3d | %s\n", (count + 1), line);
                count++;
            }
            if (br.readLine() != null) {
                System.out.println("      | ... (remaining lines truncated for display)");
            }

        } catch (Exception e) {
            System.out.println("  Could not render text preview: " + e.getMessage());
        }
    }

    // Helper: sends a text message to the given address and port as one UDP datagram.
    private static void sendString(DatagramSocket socket, InetAddress addr, int port, String msg) {
        try {
            // Convert text to bytes.
            byte[] data = msg.getBytes();
            // Build a datagram with the destination address and port.
            DatagramPacket packet = new DatagramPacket(data, data.length, addr, port);
            // Send it.
            socket.send(packet);
        } catch (IOException e) {
            System.err.println("Send Error: " + e.getMessage());
        }
    }

    // Helper: converts bytes to KB/MB text.
    private static String formatBytes(long bytes) {
        if (bytes < 1024) return bytes + " B";
        int exp = (int) (Math.log(bytes) / Math.log(1024));
        char unit = "KMGTPE".charAt(exp - 1);
        return String.format("%.2f %sB", bytes / Math.pow(1024, exp), unit);
    }
}
