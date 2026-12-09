// Experiment 11a: TCP Socket Programming for Arithmetic and Trigonometric Calculator
//
// Problem Statement:
// To develop a client-server calculator using TCP sockets that performs arithmetic and trigonometric operations
// based on client requests.
// a. Arithmetic Calculator
// File: ServerTCP.java
//
// BEGINNER NOTES:
// TCP arithmetic calculator SERVER: waits for ONE client, receives a request as text, calculates and replies with the result.
// Run order: start this ServerTCP FIRST, then start ClientTCP in a second window.

// Input/output classes.
import java.io.*;
// Networking classes (ServerSocket, Socket).
import java.net.*;

// Arithmetic calculator server.
public class ServerTCP {

    public static void main(String[] args) {
        // Port the server listens on (3333).
        final int PORT = 3333;

        try {
            // Create the TCP server socket on PORT (opens the port).
            ServerSocket ss = new ServerSocket(PORT);
            System.out.println("=================================================");
            System.out.println("       ARITHMETIC CALCULATOR SERVER (TCP)");
            System.out.println("=================================================");
            System.out.println("Server listening on port " + PORT + "...");
            System.out.println("Waiting for client connection...\n");

            // accept() BLOCKS until the client connects.
            Socket s = ss.accept();
            System.out.println("Client connected from: " + s.getInetAddress() + "\n");

            // 'din' reads requests from the client.
            DataInputStream din = new DataInputStream(s.getInputStream());
            // 'dout' sends results to the client.
            DataOutputStream dout = new DataOutputStream(s.getOutputStream());

            // Serve requests one after another until 'stop'.
            while (true) {
                // Wait for the next expression from the client.
                String input = din.readUTF();

                // 'stop' means the client wants to finish: leave the loop.
                if (input == null || input.trim().equalsIgnoreCase("stop")) {
                    System.out.println("\nClient requested termination ('stop'). Closing connection...");
                    break;
                }

                System.out.println("Received expression from client: " + input);

                // Do the calculation (see calculate() below).
                String response = calculate(input.trim());
                System.out.println("Sending result to client: " + response + "\n");

                // Send the result (or an error message) back to the client.
                dout.writeUTF(response);
                // Push it out onto the network.
                dout.flush();
            }

            // Close streams and sockets when the client is done.
            din.close();
            dout.close();
            s.close();
            ss.close();
            System.out.println("Server shut down successfully.");

        // Print any error.
        } catch (Exception e) {
            System.out.println("Server Error: " + e.getMessage());
        }
    }

    // Helper: finds the operator in text like '10 + 5', computes the answer and returns it as text.
    private static String calculate(String expr) {
        try {
            // Support formats like: "10 + 5", "10+5", "20 / 4", "2 ^ 8"
            // Find operator
            // op = the operator found, opIdx = its position in the text.
            char op = ' ';
            int opIdx = -1;

            // Check for operators: +, -, *, /, %, ^
            // Scan for one of + - * / % ^. (i > 0 skips a leading minus sign, e.g. -5 + 3.)
            for (int i = 0; i < expr.length(); i++) {
                char c = expr.charAt(i);
                if (i > 0 && (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' || c == '^')) {
                    op = c;
                    opIdx = i;
                    break;
                }
            }

            // No operator found: reply with a format error.
            if (opIdx == -1) {
                return "Error: Invalid format. Use format: <num1> <operator> <num2> (Operators: +, -, *, /, %, ^)";
            }

            // Left number = text before the operator.
            double num1 = Double.parseDouble(expr.substring(0, opIdx).trim());
            // Right number = text after the operator.
            double num2 = Double.parseDouble(expr.substring(opIdx + 1).trim());
            double result = 0;

            // Do the maths according to the operator.
            switch (op) {
                case '+':
                    result = num1 + num2;
                    break;
                case '-':
                    result = num1 - num2;
                    break;
                case '*':
                    result = num1 * num2;
                    break;
                // Division: guard against dividing by zero.
                case '/':
                    if (num2 == 0) {
                        return "Error: Division by zero is undefined!";
                    }
                    result = num1 / num2;
                    break;
                // Modulo (remainder): guard against zero as well.
                case '%':
                    if (num2 == 0) {
                        return "Error: Modulo by zero is undefined!";
                    }
                    result = num1 % num2;
                    break;
                // Power: num1 to the power num2.
                case '^':
                    result = Math.pow(num1, num2);
                    break;
                default:
                    return "Error: Unsupported operator '" + op + "'";
            }

            // Format clean output: integer if whole number, else float
            // Print whole numbers without a decimal part (15 instead of 15.0).
            if (result == (long) result) {
                return String.valueOf((long) result);
            } else {
                return String.valueOf(result);
            }

        // The text around the operator was not a valid number.
        } catch (NumberFormatException e) {
            return "Error: Invalid numbers in expression '" + expr + "'";
        } catch (Exception e) {
            return "Error: " + e.getMessage();
        }
    }
}
