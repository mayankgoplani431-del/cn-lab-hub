// Experiment 10b: TCP Berkeley Sockets for Hello Message and File Transfer
//
// Problem Statement:
// To implement client-server communication using TCP Berkeley sockets for exchanging
// b. File Transfer
// File: ServerTCP.java
//
// BEGINNER NOTES:
// TCP file transfer server. Protocol: client sends a file name -> server answers UNSUPPORTED_TYPE, FILE_NOT_FOUND,
// or FILE_FOUND followed by the file size (8 bytes) and the file bytes.
// Run order: 1) put the file you want to send (e.g. test.txt) in the SAME folder you start the server from
// 2) start ServerTCP FIRST  3) start ClientTCP in a second window and type the file name.

// Classes for reading/writing data over the socket and for reading files.
import java.io.DataInputStream;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
// Socket classes: ServerSocket (waits for clients) and Socket (one connection).
import java.net.ServerSocket;
import java.net.Socket;

// TCP file server: the client asks for a file name, the server sends that file if it exists and is a document/text type.
public class ServerTCP {

    // The port the server listens on (the client connects to the same number).
    private static final int PORT = 3333;
    // The file is read from disk and sent in pieces of this many bytes (4 KB).
    private static final int BUFFER_SIZE = 4096;

    // Program starts here.
    public static void main(String[] args) {
        try {
            // The server socket "listens" for clients on the port.
            ServerSocket serverSocket = new ServerSocket(PORT);
            System.out.println("=================================================");
            System.out.println("    DOCUMENT & TEXT FILE TRANSFER SERVER (TCP)");
            System.out.println("=================================================");
            // Tell the user the server is up.
            System.out.println("Server listening on port " + PORT + "...");

            System.out.println("Allowed formats: .txt, .pdf, .docx, .doc, .csv, .md, .log, .rtf");
            System.out.println("Blocked formats: Images, Videos, Audio, Executables");
            System.out.println("Waiting for client connection...\n");

            // accept() BLOCKS (waits) until a client connects. clientSocket is the connection to that client.
            Socket clientSocket = serverSocket.accept();
            System.out.println("Client connected from: " + clientSocket.getInetAddress() + "\n");

            // 'in' reads requests from the client, 'out' sends data to the client.
            DataInputStream in = new DataInputStream(clientSocket.getInputStream());
            DataOutputStream out = new DataOutputStream(clientSocket.getOutputStream());

            // Loop: handle one file request per iteration until the client sends 'stop'.
            while (true) {
                // The file name the client asked for (readUTF waits for the text).
                String requestedName = in.readUTF();

                // 'stop' (or no data) means the client wants to end: close everything and leave the loop.
                if (requestedName == null || requestedName.trim().equalsIgnoreCase("stop")) {
                    System.out.println("\nClient requested termination ('stop'). Closing connection...");
                    in.close();
                    out.close();
                    clientSocket.close();
                    serverSocket.close();
                    System.out.println("Server shut down successfully.");
                    break;
                }

                // Answer this one request (error word, or status + size + file bytes).
                handleRequest(requestedName, out);
            }

        // Any error is printed here.
        } catch (Exception e) {
            System.out.println("Server Error: " + e.getMessage());
        }
    }

    // Handles ONE request: checks the file type, checks the file exists, then replies.
    private static void handleRequest(String requestedName, DataOutputStream out) throws IOException {
        // Show which file was asked for.
        System.out.println("Client requested file: " + requestedName);

        // Check the file type. Images, audio, video and executables are refused.
        if (!isDocumentOrTextFile(requestedName)) {
            System.out.println("[REJECTED] '" + requestedName + "' is not a supported document/text format.");
            System.out.println("           (Images, audio, video, and executable binaries are blocked)");
            // Tell the client the type is not allowed.
            out.writeUTF("UNSUPPORTED_TYPE");
            out.flush();
            return;
        }

        // The file on the server's disk (looked up in the folder where the server was started).
        File file = new File(requestedName);

        // Does the file exist and is it a normal file (not a folder)?
        if (file.exists() && !file.isDirectory()) {
            sendFile(file, requestedName, out);
        } else {
            System.out.println("File '" + requestedName + "' not found on server.");
            // The file does not exist: tell the client.
            out.writeUTF("FILE_NOT_FOUND");
            out.flush();
        }
    }

    // Sends: "FILE_FOUND", the file size (8 bytes), then the file bytes in 4096-byte pieces.
    private static void sendFile(File file, String requestedName, DataOutputStream out) throws IOException {
        // Size of the file in bytes.
        long fileSize = file.length();
        System.out.println("File found (" + fileSize + " bytes). Sending metadata to client...");

        // Protocol step 1: tell the client the file exists...
        out.writeUTF("FILE_FOUND");
        // ...step 2: send the file size (writeLong = 8 bytes) so the client knows how many bytes to expect...
        out.writeLong(fileSize);
        out.flush();

        // ...step 3: send the file bytes. fileIn reads the file from disk.
        FileInputStream fileIn = new FileInputStream(file);
        // The file is cut into pieces of BUFFER_SIZE (4096) bytes.
        byte[] buffer = new byte[BUFFER_SIZE];
        long totalSent = 0;
        int bytesRead;

        // Read a piece from the file (bytesRead = how many bytes) and send it; stops at end of file (-1).
        while ((bytesRead = fileIn.read(buffer)) != -1) {
            out.write(buffer, 0, bytesRead);
            totalSent += bytesRead;
        }

        // ...push all data out onto the network.
        out.flush();
        // Close the file.
        fileIn.close();

        // Report that the transfer finished.
        System.out.println("File '" + requestedName + "' transferred successfully (" + totalSent + " bytes sent).\n");
    }

    // Helper: returns true only for allowed document/text file types, based on the file extension.
    private static boolean isDocumentOrTextFile(String fileName) {
        // Make the name lower case so '.TXT' and '.txt' are treated the same.
        String lowerName = fileName.toLowerCase().trim();

        // List of BLOCKED extensions (audio, video, images, executables, archives).
        String[] blockedExtensions = new String[]{".mp3", ".wav", ".aac", ".flac", ".ogg", ".wma", ".m4a", ".mp4", ".mkv", ".avi",
            ".mov", ".wmv", ".flv", ".webm", ".3gp", ".jpg", ".jpeg", ".png", ".gif", ".bmp", ".webp", ".svg", ".tiff", ".ico",
            ".exe", ".bin", ".iso", ".dll", ".zip", ".rar", ".7z", ".tar", ".gz", ".apk"};

        // If the file name ends with any blocked extension, reject it.
        for (String extension : blockedExtensions) {
            if (lowerName.endsWith(extension)) {
                return false;
            }
        }

        // List of ALLOWED extensions (documents and text).
        String[] allowedExtensions = new String[]{".txt", ".pdf", ".docx", ".doc", ".rtf", ".odt", ".csv", ".tsv", ".md", ".log", ".json",
            ".xml", ".html"};

        // If the name ends with an allowed extension, accept it.
        for (String extension : allowedExtensions) {
            if (lowerName.endsWith(extension)) {
                return true;
            }
        }

        // Unknown type: reject.
        return false;
    }
}
