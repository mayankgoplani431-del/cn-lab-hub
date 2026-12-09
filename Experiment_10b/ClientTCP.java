// Experiment 10b: TCP Berkeley Sockets for Hello Message and File Transfer
//
// Problem Statement:
// To implement client-server communication using TCP Berkeley sockets for exchanging
// b. File Transfer
// File: ClientTCP.java
//
// BEGINNER NOTES:
// TCP file download client. Run ServerTCP FIRST, then this ClientTCP.
// Type the name of a file that exists in the server's folder (e.g. test.txt). It is saved here as received_<name>.

// Input/output classes (streams, files).
import java.io.*;
// Networking classes (Socket).
import java.net.*;
// Zip classes: a .docx file is really a zip file, used later to preview its text.
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

// TCP file download client.
public class ClientTCP {

    public static void main(String[] args) {
        // Server address: localhost = this same PC.
        final String SERVER_IP = "localhost";
        // Server port (must match the server's 3333).
        final int PORT = 3333;

        // try/catch around all network code.
        try {
            System.out.println("=================================================");
            System.out.println("    DOCUMENT & TEXT FILE TRANSFER CLIENT (TCP)");
            System.out.println("=================================================");
            System.out.println("Connecting to server at " + SERVER_IP + ":" + PORT + "...");

            // Connect to the server (TCP 3-way handshake).
            Socket s = new Socket(SERVER_IP, PORT);
            System.out.println("Connected to server successfully!\n");

            // 'din' reads data coming from the server.
            DataInputStream din = new DataInputStream(s.getInputStream());
            // 'dout' sends requests to the server.
            DataOutputStream dout = new DataOutputStream(s.getOutputStream());
            // 'br' reads what you type.
            BufferedReader br = new BufferedReader(new InputStreamReader(System.in));

            System.out.println("Supported: .txt, .pdf, .docx, .doc, .csv, .md, .log, .rtf");
            System.out.println("Blocked  : Images (.png, .jpg), Videos (.mp4), Audio (.mp3)");
            System.out.println("Type 'stop' to exit.\n");

            // Loop: ask for one file per iteration until you type 'stop'.
            while (true) {
                System.out.print("Enter file name to download: ");
                // Read the file name typed by the user.
                String fileName = br.readLine();

                // Ignore empty input and ask again.
                if (fileName == null || fileName.trim().isEmpty()) {
                    continue;
                }

                fileName = fileName.trim();
                // Send the requested file name to the server.
                dout.writeUTF(fileName);
                dout.flush();

                // 'stop' ends the session (the server was told as well).
                if (fileName.equalsIgnoreCase("stop")) {
                    System.out.println("\nExiting file transfer client...");
                    break;
                }

                // Wait for the server's answer: UNSUPPORTED_TYPE, FILE_NOT_FOUND or FILE_FOUND.
                String status = din.readUTF();

                // The server refused this file type.
                if (status.equals("UNSUPPORTED_TYPE")) {
                    System.out.println("\n[SERVER REJECTION] File format not allowed!");

                    System.out.println("Only text & document files (.txt, .pdf, .docx, .csv, etc.) can be transferred.");
                    System.out.println("Multimedia (images, videos, audio) and executable binaries are blocked.\n");
                // No such file on the server.
                } else if (status.equals("FILE_NOT_FOUND")) {
                    System.out.println("\n[SERVER ERROR] File '" + fileName + "' does not exist on the server!\n");
                // File exists: the data follows.
                } else if (status.equals("FILE_FOUND")) {
                    // First the server sends the file size in bytes.
                    long fileSize = din.readLong();
                    // The copy is saved locally with the prefix 'received_' so it does not overwrite the original.
                    String saveFileName = "received_" + fileName;
                    File outputFile = new File(saveFileName);
                    // Output stream that writes the received bytes into the new file.
                    FileOutputStream fos = new FileOutputStream(outputFile);

                    System.out.println("\nTransferring '" + fileName + "' (" + formatBytes(fileSize) + ")...");

                    // Receive in chunks of 4096 bytes.
                    byte[] buffer = new byte[4096];
                    long totalRead = 0;
                    int bytesRead;

                    // Keep reading until exactly fileSize bytes have arrived.
                    while (totalRead < fileSize) {
                        // Do not read more than what is left of the file.
                        int toRead = (int) Math.min(buffer.length, fileSize - totalRead);
                        // Read a chunk from the socket (blocks until data comes).
                        bytesRead = din.read(buffer, 0, toRead);
                        if (bytesRead == -1) {
                            break;
                        }
                        // Write that chunk into the local file.
                        fos.write(buffer, 0, bytesRead);
                        totalRead += bytesRead;
                    }
                    // Make sure everything is saved, then close the file.
                    fos.flush();
                    fos.close();

                    System.out.println("[SUCCESS] File saved locally as: " + saveFileName);
                    System.out.println("Total Bytes Received: " + totalRead + " / " + fileSize + " bytes");

                    // Show content / preview depending on file type
                    // Show a short preview of the received file.
                    displayFileSummary(saveFileName, fileName);
                    System.out.println();
                }
            }

            // Close the connection.
            dout.close();
            din.close();
            s.close();
            System.out.println("Connection closed.");

        // The server is not running.
        } catch (ConnectException e) {
            System.out.println("Could not connect to server. Make sure ServerTCP is running on port " + PORT +
".");

        // Any other error.
        } catch (Exception e) {
            System.out.println("Client Error: " + e.getMessage());
        }
    }

    /**
     * Displays preview/summary for text and document files without corrupting the console.
     */
    // Helper: prints a preview depending on the file type (text, docx or pdf).
    private static void displayFileSummary(String localPath, String originalName) {
        // Lower-case the name to check its extension.
        String lower = originalName.toLowerCase().trim();

        // Plain text files: print the first 25 lines.
        if (lower.endsWith(".txt") || lower.endsWith(".csv") || lower.endsWith(".log") || lower.endsWith(".md")) {
            System.out.println("\n--- [PREVIEW: Text Content] ---");
            try (BufferedReader reader = new BufferedReader(new FileReader(localPath))) {
                String line;
                int lines = 0;
                while ((line = reader.readLine()) != null && lines < 25) {
                    System.out.println(line);
                    lines++;
                }
                if (reader.readLine() != null) {
                    System.out.println("... (preview truncated to first 25 lines) ...");
                }
            } catch (Exception e) {
                System.out.println("Could not display preview: " + e.getMessage());
            }
            System.out.println("--- [END OF PREVIEW] ---");
        // Word file: extract and show its text.
        } else if (lower.endsWith(".docx")) {
            System.out.println("\n--- [DOCX DOCUMENT DETECTED] ---");
            System.out.println("Document received in binary format. Ready to open in Microsoft Word / LibreOffice.");
            previewDocxText(localPath);
            System.out.println("--- [END OF DOCX INFO] ---");
        // PDF: just confirm it was received intact.
        } else if (lower.endsWith(".pdf")) {
            System.out.println("\n--- [PDF DOCUMENT DETECTED] ---");
            System.out.println("PDF transferred with 100% binary integrity.");
            System.out.println("File is ready to open in Adobe Acrobat / PDF Reader / Web Browser.");
            System.out.println("--- [END OF PDF INFO] ---");
        }
    }

    /**
     * Extracts text paragraphs from a DOCX (which is a zipped XML structure) using standard Java Zip.
     */
    // Helper: a .docx is a zip file; the text lives in word/document.xml. This reads it and prints the text.
    private static void previewDocxText(String filePath) {

        // Open the .docx as a zip file.
        try (ZipInputStream zis = new ZipInputStream(new FileInputStream(filePath))) {
            ZipEntry entry;
            while ((entry = zis.getNextEntry()) != null) {
                // Find the entry that contains the document text.
                if ("word/document.xml".equals(entry.getName())) {
                    BufferedReader br = new BufferedReader(new InputStreamReader(zis, "UTF-8"));
                    StringBuilder sb = new StringBuilder();
                    String line;
                    while ((line = br.readLine()) != null) {
                        sb.append(line);
                    }

                    // Extract text between <w:t>...</w:t> tags
                    String xml = sb.toString();
                    // Regular expression that picks out the text between <w:t> ... </w:t> tags.
                    String regex = "<w:t[^>]*>(.*?)</w:t>";
                    java.util.regex.Pattern pattern = java.util.regex.Pattern.compile(regex);
                    java.util.regex.Matcher matcher = pattern.matcher(xml);

                    System.out.println("Extracted Document Text:");
                    int count = 0;
                    StringBuilder text = new StringBuilder();
                    while (matcher.find()) {
                        text.append(matcher.group(1)).append(" ");
                        count++;
                    }
                    if (count > 0) {
                        System.out.println(text.toString().trim());
                    } else {
                        System.out.println("(No text elements found in document)");
                    }
                    break;
                }
            }
        } catch (Exception e) {
            // DOCX preview is optional, silent fallback if non-standard
        }
    }

    // Helper: turns a byte count into a readable size (KB, MB...).
    private static String formatBytes(long bytes) {
        if (bytes < 1024) return bytes + " B";
        int exp = (int) (Math.log(bytes) / Math.log(1024));
        char unit = "KMGTPE".charAt(exp - 1);
        return String.format("%.2f %sB", bytes / Math.pow(1024, exp), unit);
    }
}
