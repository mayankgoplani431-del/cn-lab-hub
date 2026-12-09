// Experiment 11b: TCP Socket Programming for Arithmetic and Trigonometric Calculator
//
// Problem Statement:
// To develop a client-server calculator using TCP sockets that performs arithmetic and trigonometric operations
// based on client requests.
// b. Trignometric Calculator
// File: ClientTCP.java
//
// BEGINNER NOTES:
// TCP trigonometric calculator CLIENT: you type a request, it is sent to the server, the server calculates and sends the result back.
// Run order: start ServerTCP FIRST (in one window), then run this ClientTCP in a second window.
// Example input: sin 30   or   cos 45   or   sin 1.57 rad   Type 'stop' to quit.

// Input/output classes.
import java.io.*;
// Networking classes (Socket).
import java.net.*;

// Trigonometric calculator client.
public class ClientTCP {

    public static void main(String[] args) {
        // Server address: localhost = this same PC.
        final String SERVER_IP = "localhost";

        // Server port; must match the server (3333).
        final int PORT = 3333;

        try {
            System.out.println("=================================================");
            System.out.println("      TRIGONOMETRIC CALCULATOR CLIENT (TCP)");
            System.out.println("=================================================");
            System.out.println("Connecting to server at " + SERVER_IP + ":" + PORT + "...");

            // Connect to the server (TCP 3-way handshake).
            Socket s = new Socket(SERVER_IP, PORT);
            System.out.println("Connected to server successfully!\n");

            // 'din' reads the server's answers.
            DataInputStream din = new DataInputStream(s.getInputStream());
            // 'dout' sends requests to the server.
            DataOutputStream dout = new DataOutputStream(s.getOutputStream());
            // 'br' reads what you type.
            BufferedReader br = new BufferedReader(new InputStreamReader(System.in));

            System.out.println("Usage examples:");
            System.out.println("  - Degrees: 'sin 30', 'cos 45', 'tan 60', 'cot 45', 'sec 60', 'cosec 30'");
            System.out.println("  - Radians: 'sin 1.57 rad', 'cos 3.14 rad'");
            System.out.println("Type 'stop' to exit.\n");

            // str = your request, str2 = the server's result.
            String str = "", str2 = "";
            // Repeat until you type 'stop'.
            while (!str.equalsIgnoreCase("stop")) {
                System.out.print("Enter Trig Request (e.g. 'sin 30'): ");
                // Read a request such as 'sin 30'.
                str = br.readLine();

                // Ignore empty input.
                if (str == null || str.trim().isEmpty()) {
                    continue;
                }

                // Send the request to the server as text.
                dout.writeUTF(str.trim());
                // Push the data onto the network immediately.
                dout.flush();

                // 'stop' ends the session after informing the server.
                if (str.trim().equalsIgnoreCase("stop")) {
                    System.out.println("\nExiting trigonometric calculator client...");
                    break;
                }

                // Wait for the result.
                str2 = din.readUTF();
                System.out.println("Server Result: " + str2 + "\n");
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
}
