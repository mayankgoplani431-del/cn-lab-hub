// Experiment 12b: TCP Socket Programming for Audio and Video File Transfer
//
// Problem Statement:
// To implement a client-server application using TCP sockets for transferring audio and video files between two
// systems.
// b. Video File
// File: Sender.java
//
// BEGINNER NOTES:
// TCP VIDEO file transfer. This program is the SENDER (client side). It asks for a video file (e.g. clip.mp4) and sends it.
// Protocol: sender sends 1) file name  2) file size (8 bytes)  3) the raw file bytes.
// Run order: start Receiver FIRST, then run this Sender in a second window and type the file name.

// Input/output classes (streams, files).
import java.io.*;
// Networking classes (Socket).
import java.net.*;
// Scanner reads what you type on the keyboard.
import java.util.Scanner;

// The SENDER is the TCP client: it connects to the receiver and uploads the file.
public class Sender {
    public static void main(String[] args) {
        // Receiver address. 'localhost' = this same PC; use the other PC's IP for a real two-computer transfer.
        String serverAddress = "localhost";
        // Receiver's port number (must match the Receiver).
        int port = 5000;

        // try-with-resources: the Scanner is closed automatically at the end.
        try (Scanner scanner = new Scanner(System.in)) {
            // 1. Prompt user for the file
            // Ask the user which file to send.
            System.out.print("Enter the Audio/Video file name or path to transfer: ");
            // Read the file name/path typed by the user.
            String filePath = scanner.nextLine();
            // Java File object that represents that file on disk.
            File file = new File(filePath);

            // Verify file exists
            // Stop with an error if the file is missing or is a folder.
            if (!file.exists() || !file.isFile()) {

                System.out.println("Error: File does not exist or is not a valid file.");
                return;
            }

            // Display details in terminal
            // Show name, path and size of the file.
            System.out.println("\n--- File Details ---");
            System.out.println("Name: " + file.getName());
            System.out.println("Path: " + file.getAbsolutePath());
            System.out.println("Size: " + file.length() + " bytes");
            System.out.println("--------------------\n");

            // 2. Connect to receiver and send data
            // Connect to the receiver over TCP (3-way handshake); streams are closed automatically afterwards.
            try (Socket socket = new Socket(serverAddress, port);
                 DataOutputStream dataOut = new DataOutputStream(socket.getOutputStream());
                 FileInputStream fileIn = new FileInputStream(file)) {

                // Connection is established.
                System.out.println("Connected to receiver. Initiating transfer...");

                // Send the file metadata (name and size) first
                // Protocol step 1: send the file NAME...
                dataOut.writeUTF(file.getName());
                // ...step 2: send the file SIZE in bytes...
                dataOut.writeLong(file.length());

                // Send the actual media file bytes
                // ...step 3: send the file content in 4096-byte chunks.
                byte[] buffer = new byte[4096];
                int bytesRead;
                long totalSent = 0;

                // Read a chunk from the file (returns -1 at the end of the file) and send it to the receiver.
                while ((bytesRead = fileIn.read(buffer)) != -1) {
                    dataOut.write(buffer, 0, bytesRead);
                    totalSent += bytesRead;
                }

                // Whole file has been sent.
                System.out.println("Transfer complete! Total bytes sent: " + totalSent);

            // Network or file error (for example the Receiver is not running).
            } catch (IOException e) {
                System.out.println("Network Error: " + e.getMessage());
            }
        }
    }
}
