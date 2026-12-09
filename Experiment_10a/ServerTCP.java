// Experiment 10a: TCP Berkeley Sockets for Hello Message and File Transfer
//
// Problem Statement:
// To implement client-server communication using TCP Berkeley sockets for exchanging
// a. Hello Message
// File: ServerTCP.java
//
// BEGINNER NOTES:
// Simple TCP client/server 'Hello' chat. TCP is connection oriented: the client connects, then both sides exchange messages.
// Run order: 1) start ServerTCP FIRST (it waits for the client)  2) start ClientTCP in a second window.
// Type 'hello' in the client, the server shows it; type a reply on the server. Type 'stop' on the client to end.

// Networking classes: Socket and ServerSocket.
import java.net.*;
// Input/output classes: DataInputStream, DataOutputStream, BufferedReader.
import java.io.*;

// TCP chat server. It receives a message from the client, then you type a reply (they take turns).
public class ServerTCP {
    public static void main(String args[])throws Exception{
        // Create a TCP server socket listening on port 3333 (the client must connect to this same port).
        ServerSocket ss=new ServerSocket(3333);
        // accept() BLOCKS until a client connects (TCP 3-way handshake). 's' is the connection to that client.
        Socket s=ss.accept();
        // 'din' reads data that arrives from the client.
        DataInputStream din=new DataInputStream(s.getInputStream());
        // 'dout' sends data to the client.
        DataOutputStream dout=new DataOutputStream(s.getOutputStream());
        // 'br' reads what YOU type on the server keyboard.
        BufferedReader br=new BufferedReader(new InputStreamReader(System.in));

        // str = message from client, str2 = reply typed by server.
        String str="",str2="";
        // Keep chatting until the client sends the word 'stop'.
        while(!str.equals("stop")){
            // Wait for a text message from the client (UTF = text encoding).
            str=din.readUTF();
            // Show the client's message.
            System.out.println("client says: "+str);
            // Read the reply you type on the keyboard.
            str2=br.readLine();
            // Send the reply to the client over TCP.
            dout.writeUTF(str2);
            // Flush = push the data out of the buffer onto the network immediately.
            dout.flush();

        }
        // Close the streams and sockets when finished (TCP FIN).
        din.close();
        s.close();
        ss.close();
    }}
