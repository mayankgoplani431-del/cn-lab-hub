// Experiment 12b: TCP Socket Programming for Audio and Video File Transfer
//
// Problem Statement:
// To implement a client-server application using TCP sockets for transferring audio and video files between two
// systems.
// b. Video File
// File: Receiver.java
//
// BEGINNER NOTES:
// TCP VIDEO file transfer. This program is the RECEIVER (server side). It waits, then receives a video file and saves it as received_<name>.
// Protocol: sender sends 1) file name  2) file size (8 bytes)  3) the raw file bytes.
// Run order: start Receiver FIRST (it waits on port 5000), then run Sender in a second window.
// Both programs must be run from a folder where Java can find them; put the file to send in the Sender's folder.

// Input/output classes (streams, files).
import java.io.*;
// Networking classes (ServerSocket, Socket).
import java.net.*;

// The RECEIVER is the TCP server: it waits for the sender and saves the incoming file.
public class Receiver {
    public static void main(String[] args) throws Exception {
        // Port to listen on. The Sender must use the same port.
        int port = 5000;

        // Create the TCP server socket: opens the port so the sender can connect.
        ServerSocket serverSocket = new ServerSocket(port);
        System.out.println("Receiver is listening on port " + port + "...");

        // Wait for sender to connect
        // accept() BLOCKS until the sender connects (TCP 3-way handshake).
        Socket socket = serverSocket.accept();
        // 'dataIn' reads data (text, numbers, bytes) arriving from the sender.
        DataInputStream dataIn = new DataInputStream(socket.getInputStream());

        System.out.println("Sender connected.");

        // 1. Read the file metadata (name and size)
        // Step 1 of the protocol: the sender first sends the FILE NAME...
        String fileName = dataIn.readUTF();
        // ...then the FILE SIZE in bytes, so we know how many bytes follow.
        long fileSize = dataIn.readLong();

        // Convert to lowercase for reliable extension checking
        // Lower-case the name so '.MP3' and '.mp3' both match.
        String lowerCaseName = fileName.toLowerCase();

        // Validate if the file is an allowed Audio or Video format
        // Is it an allowed AUDIO type? (.mp3 .wav .aac)
        boolean isAudio = lowerCaseName.endsWith(".mp3") || lowerCaseName.endsWith(".wav") ||
lowerCaseName.endsWith(".aac");
        // Is it an allowed VIDEO type? (.mp4 .mkv .avi .mov)
        boolean isVideo = lowerCaseName.endsWith(".mp4") || lowerCaseName.endsWith(".mkv") ||
lowerCaseName.endsWith(".avi") || lowerCaseName.endsWith(".mov");

        // Neither audio nor video: refuse the transfer, close everything and stop.
        if (!isAudio && !isVideo) {
            System.out.println("Transfer rejected. Only Audio (.mp3, .wav, .aac) or Video (.mp4, .mkv, .avi, .mov) files are allowed.");
            System.out.println("Attempted file: " + fileName);

            dataIn.close();
            socket.close();
            serverSocket.close();
            return; // Stop execution
        }

        // Show details about the file that is arriving.
        System.out.println("\n--- Incoming Transfer ---");
        System.out.println("File Name: " + fileName);
        System.out.println("File Type: " + (isAudio ? "Audio File" : "Video File"));
        System.out.println("File Size: " + fileSize + " bytes");
        System.out.println("-------------------------\n");

        // Prepend a prefix to avoid overwriting the local file if testing in the same folder

        // Local name for the copy: 'received_' + original name, so the original is not overwritten when testing on one PC.
        String saveAs = "received_" + fileName;

        // 2. Read the file bytes and save to disk
        // Output stream that writes the received bytes into a new file on disk.
        FileOutputStream fileOut = new FileOutputStream(saveAs);
        // Receive in chunks of 4096 bytes (a buffer is a small temporary byte array).
        byte[] buffer = new byte[4096];
        int bytesRead;
        long totalReceived = 0;

        System.out.println("Receiving media data...");

        // Read only up to the expected file size
        // Step 2: read chunks from the socket until exactly fileSize bytes have arrived (never read past the file).
        while (totalReceived < fileSize &&
              (bytesRead = dataIn.read(buffer, 0, (int)Math.min(buffer.length, fileSize - totalReceived))) != -1) {
            // Write the chunk just read into the file.
            fileOut.write(buffer, 0, bytesRead);
            totalReceived += bytesRead;
        }

        // All bytes received.
        System.out.println("Transfer complete! File saved as: " + saveAs);

        // Close resources
        // Close the file and the TCP connection (FIN packets are exchanged).
        fileOut.close();
        dataIn.close();
        socket.close();
        serverSocket.close();
    }
}
