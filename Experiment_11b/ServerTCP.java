// Experiment 11b: TCP Socket Programming for Arithmetic and Trigonometric Calculator
//
// Problem Statement:
// To develop a client-server calculator using TCP sockets that performs arithmetic and trigonometric operations
// based on client requests.
// b. Trignometric Calculator
// File: ServerTCP.java
//
// BEGINNER NOTES:
// TCP trigonometric calculator SERVER: waits for ONE client, receives a request as text, calculates and replies with the result.
// Run order: start this ServerTCP FIRST, then start ClientTCP in a second window.

// Input/output classes.
import java.io.*;
// Networking classes.
import java.net.*;

// Trigonometric calculator server.
public class ServerTCP {

    public static void main(String[] args) {
        // Port the server listens on (3333).
        final int PORT = 3333;

        try {
            // Create the TCP server socket on PORT.
            ServerSocket ss = new ServerSocket(PORT);
            System.out.println("=================================================");
            System.out.println("      TRIGONOMETRIC CALCULATOR SERVER (TCP)");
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

            // Serve requests until the client sends 'stop'.
            while (true) {
                // Wait for the next request.
                String input = din.readUTF();

                // 'stop' means finish.
                if (input == null || input.trim().equalsIgnoreCase("stop")) {
                    System.out.println("\nClient requested termination ('stop'). Closing connection...");
                    break;
                }

                System.out.println("Received request from client: " + input);

                // Calculate the answer (see calculateTrig() below).
                String response = calculateTrig(input.trim());
                System.out.println("Sending result to client: " + response + "\n");

                // Send the result back.
                dout.writeUTF(response);
                // Push it out onto the network.
                dout.flush();
            }

            // Close streams and sockets.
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

    // Helper: reads 'function angle [rad]', computes it and returns the result as text.
    private static String calculateTrig(String input) {
        try {
            // Expected formats: "sin 30", "cos 45", "tan 60 deg", "sin 1.57 rad", "sin(30)"
            // Remove brackets so 'sin(30)' also works, then split into words.
            String cleaned = input.replace("(", " ").replace(")", "").trim();
            String[] parts = cleaned.split("\\s+");

            if (parts.length < 2) {
                return "Error: Invalid format. Use: <function> <angle> [deg/rad] (e.g., 'sin 30', 'cos 45', 'tan 60 deg')";
            }

            // func = sin/cos/tan/cot/sec/cosec; the angle is the second word.
            String func = parts[0].toLowerCase();
            double angle = Double.parseDouble(parts[1]);

            // Angles are DEGREES unless the word 'rad' is added at the end.
            boolean isRadians = false;

            if (parts.length >= 3 && parts[2].equalsIgnoreCase("rad")) {
                isRadians = true;
            }

            // Java's Math functions need radians, so convert degrees to radians.
            double rad = isRadians ? angle : Math.toRadians(angle);
            double result = 0;

            // Normalize angle for degree checks
            // Angle in degrees reduced to 0..360, used to detect undefined cases such as tan 90.
            double deg = isRadians ? Math.toDegrees(angle) : angle;
            double normalizedDeg = ((deg % 360) + 360) % 360;

            // Choose the trigonometric function.
            switch (func) {
                case "sin":
                    result = Math.sin(rad);
                    break;

                case "cos":
                    result = Math.cos(rad);
                    break;

                // tan is undefined at 90 and 270 degrees.
                case "tan":
                    if (Math.abs(normalizedDeg - 90) < 1e-6 || Math.abs(normalizedDeg - 270) < 1e-6) {
                        return "Undefined (tan " + angle + "° tends to infinity)";
                    }
                    result = Math.tan(rad);
                    break;

                // cot = 1/tan, undefined at 0, 180, 360.
                case "cot":
                    if (Math.abs(normalizedDeg - 0) < 1e-6 || Math.abs(normalizedDeg - 180) < 1e-6 ||
Math.abs(normalizedDeg - 360) < 1e-6) {
                        return "Undefined (cot " + angle + "° is undefined)";
                    }
                    result = 1.0 / Math.tan(rad);
                    break;

                // sec = 1/cos, undefined at 90 and 270.
                case "sec":
                    if (Math.abs(normalizedDeg - 90) < 1e-6 || Math.abs(normalizedDeg - 270) < 1e-6) {
                        return "Undefined (sec " + angle + "° is undefined)";
                    }
                    result = 1.0 / Math.cos(rad);
                    break;

                // cosec (csc) = 1/sin, undefined at 0, 180, 360.
                case "cosec":

                case "csc":
                    if (Math.abs(normalizedDeg - 0) < 1e-6 || Math.abs(normalizedDeg - 180) < 1e-6 ||
Math.abs(normalizedDeg - 360) < 1e-6) {
                        return "Undefined (cosec " + angle + "° is undefined)";
                    }
                    result = 1.0 / Math.sin(rad);
                    break;

                default:
                    return "Error: Unknown trigonometric function '" + func + "'. Supported: sin, cos, tan, cot, sec, cosec";
            }

            // Clean up floating point approximations near 0 or 1
            // Clean tiny floating-point errors (e.g. sin 180 gives 1e-16 instead of 0).
            if (Math.abs(result) < 1e-12) {
                result = 0.0;
            } else if (Math.abs(result - 1.0) < 1e-12) {
                result = 1.0;
            } else if (Math.abs(result + 1.0) < 1e-12) {
                result = -1.0;
            }

            // Format to 6 decimal places or integer if whole
            // Whole numbers are printed without decimals, others with 6 decimals.
            if (result == (long) result) {
                return String.valueOf((long) result);
            } else {
                return String.format("%.6f", result);
            }

        // The angle was not a valid number.
        } catch (NumberFormatException e) {
            return "Error: Invalid angle value in '" + input + "'";
        } catch (Exception e) {
            return "Error: " + e.getMessage();
        }
    }
}
