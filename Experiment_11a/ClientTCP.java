// Experiment 11a: TCP Socket Programming for Arithmetic and Trigonometric Calculator
//
// Problem Statement:
// To develop a client-server calculator using TCP sockets that performs arithmetic and trigonometric operations
// based on client requests.
// a. Arithmetic Calculator
// File: ClientTCP.java
//
// BEGINNER NOTES:
// TCP arithmetic calculator CLIENT: you type a request, it is sent to the server, the server calculates and sends the result back.
// Run order: start ServerTCP FIRST (in one window), then run this ClientTCP in a second window.
// Example input: 10 + 5   or   20 / 4   or   2 ^ 8   Type 'stop' to quit.

// Input/output classes (streams, readers).
import java.io.*;
// Networking classes (Socket).
import java.net.*;

// Arithmetic calculator client.
public class ClientTCP {

    public static void main(String[] args) {
        // Server address: 127.0.0.1 = this same PC.
        final String SERVER_IP = "127.0.0.1";
        // Server port; must match the server (3333).
        final int PORT = 3333;

        try {
            System.out.println("=================================================");
            System.out.println("       ARITHMETIC CALCULATOR CLIENT (TCP)");
            System.out.println("=================================================");
            System.out.println("Connecting to server at " + SERVER_IP + ":" + PORT + "...");

            // Connect to the server (TCP 3-way handshake).
            Socket s = new Socket(SERVER_IP, PORT);
            System.out.println("Connected to server successfully!\n");

            // 'din' reads the server's answers.
            DataInputStream din = new DataInputStream(s.getInputStream());
            // 'dout' sends requests to the server.
            DataOutputStream dout = new DataOutputStream(s.getOutputStream());
            // 'br' reads what you type on the keyboard.
            BufferedReader br = new BufferedReader(new InputStreamReader(System.in));

            System.out.println("Enter arithmetic expressions (e.g., '10 + 5', '20 / 4', '2 ^ 8').");
            System.out.println("Supported operators: +, -, *, /, %, ^");
            System.out.println("Type 'stop' to exit.\n");

            // str = your expression, str2 = the server's result.
            String str = "", str2 = "";
            // Repeat until you type 'stop'.
            while (!str.equalsIgnoreCase("stop")) {
                System.out.print("Enter Expression: ");
                // Read an expression such as '10 + 5'.
                str = br.readLine();

                // Ignore empty input and ask again.
                if (str == null || str.trim().isEmpty()) {
                    continue;
                }

                // Send the expression to the server as text.
                dout.writeUTF(str.trim());

                // Push the data onto the network immediately.
                dout.flush();

                // 'stop' ends the session after informing the server.
                if (str.trim().equalsIgnoreCase("stop")) {
                    System.out.println("\nExiting calculator client...");
                    break;
                }

                // Wait for the server's result.
                str2 = din.readUTF();
                // Show the result.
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
