// Experiment 10a: TCP Berkeley Sockets for Hello Message and File Transfer
//
// Problem Statement:
// To implement client-server communication using TCP Berkeley sockets for exchanging
// a. Hello Message
// File: ClientTCP.java
//
// BEGINNER NOTES:
// Simple TCP 'Hello' chat client. Run ServerTCP FIRST, then this ClientTCP in a second window.
// Type a message (e.g. hello) and press Enter; the server replies. Type 'stop' to end.

// Networking classes: Socket.
import java.net.*;
// Input/output classes.
import java.io.*;

// TCP chat client: you type a message, it is sent to the server, then the server's reply is shown.
public class ClientTCP {

    public static void main(String args[])throws Exception{
        // Connect to the server: IP 127.0.0.1 (this PC) on port 3333. This performs the TCP 3-way handshake.
        Socket s=new Socket("127.0.0.1",3333);
        // 'din' reads data coming from the server.
        DataInputStream din=new DataInputStream(s.getInputStream());
        // 'dout' sends data to the server.
        DataOutputStream dout=new DataOutputStream(s.getOutputStream());
        // 'br' reads what you type on the keyboard.
        BufferedReader br=new BufferedReader(new InputStreamReader(System.in));

        // str = what you typed, str2 = what the server replied.
        String str="",str2="";
        // Repeat until you type 'stop'.
        while(!str.equals("stop")){
            // Read a line typed on the keyboard.
            str=br.readLine();
            // Send that line to the server.
            dout.writeUTF(str);
            // Push the data out onto the network immediately.
            dout.flush();
            // Wait for the server's reply.
            str2=din.readUTF();
            // Display the reply.
            System.out.println("Server says: "+str2);
        }

        // Close the connection when you typed 'stop'.
        dout.close();
        s.close();
    }}
