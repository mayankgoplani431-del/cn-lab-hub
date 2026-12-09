// Experiment 17: Analysis of Ethernet, IP, TCP, and UDP Packet Formats Using Wireshark
//
// Problem Statement:
// To capture and analyze Ethernet, IP, TCP, and UDP packet formats using Wireshark and identify important
// protocol header fields.
// File: PacketAnalyzer.java
//
// BEGINNER NOTES:
// This program decodes a packet by hand. Packet layers (outside to inside): Ethernet (14 bytes) -> IP (20 bytes IPv4) -> TCP/UDP -> data.
// It prints the important header fields (MAC addresses, EtherType, IP addresses, TTL, ports, sequence numbers).
// Run with the built-in sample packet:  java PacketAnalyzer
// Or pass your own packet as a hex string copied from Wireshark:  java PacketAnalyzer 000c296bf423...

// ByteBuffer helps read multi-byte numbers (like 4-byte TCP sequence numbers) from raw bytes.
import java.nio.ByteBuffer;

// Reads a captured packet written as a hex string and decodes its Ethernet, IP and TCP/UDP header fields by hand.
public class PacketAnalyzer {

    // Program starts here.
    public static void main(String[] args) {
        // The packet as hex text: every 2 hex characters = 1 byte.
        String hexFrame;

        // Check if the user passed a packet string via the terminal
        // If you passed a hex string on the command line (copy it from Wireshark: right-click packet > Copy > ...as a Hex Stream), use it.
        if (args.length > 0) {
            // Remove spaces, ':' and '+' characters so only hex digits remain.
            hexFrame = args[0].replaceAll("[\\s+:]", "");
            System.out.println("Analyzing packet provided from terminal input...");
        // No argument: use the built-in sample packet below.
        } else {
            // Fallback default sample if run empty

            // Sample frame (a UDP packet). Start of the hex = Ethernet header, then IP header, then UDP header, then data.
            hexFrame =
"000c296bf423000c293cf21108004500002b0001000040117cc47f0000017f000001138913890017aaaa48454c4c4f";
            System.out.println("No terminal argument detected. Analyzing default sample packet...");
        }

        // Convert the hex text to bytes and decode it; show an error if the text is not valid hex.
        try {
            // Convert the hex text into a byte array.
            byte[] packet = hexStringToByteArray(hexFrame);
            // Decode and print all the layers.
            parsePacket(packet);
        } catch (Exception e) {
            System.out.println("Error parsing packet frame. Ensure your hex string is a valid sequence.");
            e.printStackTrace();
        }
    }

    // Decodes layer by layer: Ethernet first, then IP, then TCP/UDP.
    private static void parsePacket(byte[] packet) {
        System.out.println("\n=============================================");
        System.out.println("        WIRESHARK PACKET ANALYSIS REPORT     ");
        System.out.println("=============================================");

        // 'offset' = position (byte number) in the packet where the next header starts.
        int offset = 0;

        // 1. DATA LINK LAYER: ETHERNET II
        System.out.println("\n ETHERNET II LAYER DETAILS");
        // Ethernet header, bytes 0-5: destination MAC address.
        String destMac = getMacAddress(packet, offset);
        // Bytes 6-11: source MAC address.
        String srcMac = getMacAddress(packet, offset + 6);
        // Bytes 12-13: EtherType says which protocol is inside (0x0800 = IPv4, 0x86DD = IPv6, 0x8100 = VLAN tag). (x << 8) | y joins two bytes into one number.
        int etherType = ((packet[offset + 12] & 0xFF) << 8) | (packet[offset + 13] & 0xFF);

        System.out.println(" -> Destination MAC : " + destMac);
        System.out.println(" -> Source MAC      : " + srcMac);
        System.out.printf(" -> EtherType       : 0x%04X ", etherType);

        // The Ethernet header is 14 bytes long, so move forward by 14.
        offset += 14; // Move past standard 14-byte Ethernet header

        // Dynamic VLAN check (0x8100)
        // VLAN-tagged frame: a 4-byte 802.1Q tag sits before the real EtherType.
        if (etherType == 0x8100) {
            System.out.println("(802.1Q VLAN Tagged)");
            // Read the inner actual EtherType located after the 4-byte VLAN tag
            // Read the real EtherType that follows the VLAN tag.
            etherType = ((packet[offset + 2] & 0xFF) << 8) | (packet[offset + 3] & 0xFF);
            System.out.printf(" -> Real EtherType  : 0x%04X ", etherType);
            offset += 4; // Advance pointer over the 4-byte VLAN tag safely
        }

        // IPv4 packet inside: decode the IPv4 header.
        if (etherType == 0x0800) {
            System.out.println("(IPv4 Protocol)");

            parseIPv4(packet, offset);
        // IPv6 packet inside: decode the IPv6 header.
        } else if (etherType == 0x86DD) {
            System.out.println("(IPv6 Protocol)");
            parseIPv6(packet, offset);
        } else {
            System.out.println("(Other / Unsupported Protocol Layer)");
        }
        System.out.println("=============================================\n");
    }

    // Decodes the IPv4 header (20 bytes or more).
    private static void parseIPv4(byte[] packet, int offset) {
        System.out.println("\n INTERNET PROTOCOL (IP) LAYER DETAILS");
        // First 4 bits of the first byte = IP version (4).
        int version = (packet[offset] >> 4) & 0x0F;
        // Next 4 bits = header length in 32-bit words, so multiply by 4 to get bytes (5 x 4 = 20).
        int ipHeaderLength = (packet[offset] & 0x0F) * 4;
        // Bytes 2-3: total length of the IP packet (header + data).
        int totalLength = ((packet[offset + 2] & 0xFF) << 8) | (packet[offset + 3] & 0xFF);
        // Byte 8: Time To Live, reduced by 1 at every router.
        int ttl = packet[offset + 8] & 0xFF;
        // Byte 9: protocol number of the payload (6 = TCP, 17 = UDP).
        int protocol = packet[offset + 9] & 0xFF;

        // Bytes 12-15: source IP address.
        String srcIp = getIpAddressv4(packet, offset + 12);
        // Bytes 16-19: destination IP address.
        String destIp = getIpAddressv4(packet, offset + 16);

        System.out.println(" -> IP Version      : IPv" + version);
        System.out.println(" -> Header Length   : " + ipHeaderLength + " bytes");
        System.out.println(" -> Total Length    : " + totalLength + " bytes");
        System.out.println(" -> Time To Live    : " + ttl);
        System.out.print(" -> Next Protocol   : " + protocol + " ");

        // Name the protocol for display.
        if (protocol == 6) System.out.println("(TCP)");
        else if (protocol == 17) System.out.println("(UDP)");
        else System.out.println("(Other)");

        System.out.println(" -> Source IP       : " + srcIp);
        System.out.println(" -> Destination IP  : " + destIp);

        // The TCP/UDP header starts right after the IP header.
        parseTransportLayer(packet, offset + ipHeaderLength, protocol);
    }

    // Decodes the fixed 40-byte IPv6 header.
    private static void parseIPv6(byte[] packet, int offset) {
        System.out.println("\n INTERNET PROTOCOL (IP) LAYER DETAILS");
        int version = (packet[offset] >> 4) & 0x0F;
        // Bytes 4-5: length of the data after the IPv6 header.
        int payloadLength = ((packet[offset + 4] & 0xFF) << 8) | (packet[offset + 5] & 0xFF);
        // Byte 6: what comes next (6 = TCP, 17 = UDP). This is the IPv6 equivalent of 'protocol'.
        int nextHeader = packet[offset + 6] & 0xFF;
        // Byte 7: hop limit = the IPv6 version of TTL.
        int hopLimit = packet[offset + 7] & 0xFF;

        // Bytes 8-23: source IPv6 address (16 bytes).
        String srcIp = getIpAddressv6(packet, offset + 8);

        // Bytes 24-39: destination IPv6 address.
        String destIp = getIpAddressv6(packet, offset + 24);

        System.out.println(" -> IP Version      : IPv" + version);
        System.out.println(" -> Payload Length  : " + payloadLength + " bytes");
        System.out.print(" -> Next Header     : " + nextHeader + " ");
        if (nextHeader == 6) System.out.println("(TCP)");
        else if (nextHeader == 17) System.out.println("(UDP)");
        else System.out.println("(Other)");

        System.out.println(" -> Hop Limit       : " + hopLimit);
        System.out.println(" -> Source IP       : " + srcIp);
        System.out.println(" -> Destination IP  : " + destIp);

        // The IPv6 header is always 40 bytes, so TCP/UDP starts 40 bytes later.
        parseTransportLayer(packet, offset + 40, nextHeader);
    }

    // Decodes the TCP or UDP header.
    private static void parseTransportLayer(byte[] packet, int offset, int protocol) {
        // UDP: header is only 8 bytes (source port, destination port, length, checksum).
        if (protocol == 17) {
            System.out.println("\n[3 & 4] USER DATAGRAM PROTOCOL (UDP) LAYER DETAILS");
            // First 2 bytes: source port.
            int srcPort = ((packet[offset] & 0xFF) << 8) | (packet[offset + 1] & 0xFF);
            // Next 2 bytes: destination port.
            int destPort = ((packet[offset + 2] & 0xFF) << 8) | (packet[offset + 3] & 0xFF);
            // Next 2 bytes: UDP length (header + data).
            int udpLength = ((packet[offset + 4] & 0xFF) << 8) | (packet[offset + 5] & 0xFF);

            System.out.println(" -> Source Port     : " + srcPort);
            System.out.println(" -> Destination Port: " + destPort);
            System.out.println(" -> UDP Length      : " + udpLength + " bytes");

        // TCP header (20 bytes or more).
        } else if (protocol == 6) {
            System.out.println("\n[3 & 4] TRANSMISSION CONTROL PROTOCOL (TCP) LAYER DETAILS");
            // First 2 bytes: source port.
            int srcPort = ((packet[offset] & 0xFF) << 8) | (packet[offset + 1] & 0xFF);
            // Next 2 bytes: destination port.
            int destPort = ((packet[offset + 2] & 0xFF) << 8) | (packet[offset + 3] & 0xFF);
            // Bytes 4-7: TCP sequence number (4 bytes, read as an unsigned number).
            long seqNumber = ByteBuffer.wrap(packet, offset + 4, 4).getInt() & 0xFFFFFFFFL;
            // Bytes 8-11: TCP acknowledgement number.
            long ackNumber = ByteBuffer.wrap(packet, offset + 8, 4).getInt() & 0xFFFFFFFFL;
            // Upper 4 bits of byte 12 = TCP header length in 32-bit words (multiply by 4).
            int tcpHeaderLength = ((packet[offset + 12] >> 4) & 0x0F) * 4;

            System.out.println(" -> Source Port     : " + srcPort);
            System.out.println(" -> Destination Port: " + destPort);
            System.out.println(" -> Sequence Number : " + seqNumber);
            System.out.println(" -> Ack Number      : " + ackNumber);
            System.out.println(" -> Header Length   : " + tcpHeaderLength + " bytes");
        }
    }

    // Helper: turns 4 bytes into dotted text like 127.0.0.1. '& 0xFF' makes Java's signed byte a number 0-255.
    private static String getIpAddressv4(byte[] bytes, int offset) {
        return (bytes[offset] & 0xFF) + "." + (bytes[offset + 1] & 0xFF) + "." +

               (bytes[offset + 2] & 0xFF) + "." + (bytes[offset + 3] & 0xFF);
    }

    // Helper: turns 16 bytes into IPv6 text (groups of 4 hex digits).
    private static String getIpAddressv6(byte[] bytes, int offset) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < 16; i += 2) {
            int b1 = bytes[offset + i] & 0xFF;
            int b2 = bytes[offset + i + 1] & 0xFF;
            sb.append(String.format("%02x%02x", b1, b2));
            if (i < 14) sb.append(":");
        }
        return sb.toString();
    }

    // Helper: turns 6 bytes into a MAC address like 00:0c:29:6b:f4:23.
    private static String getMacAddress(byte[] bytes, int offset) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < 6; i++) {
            sb.append(String.format("%02x", bytes[offset + i]));
            if (i < 5) sb.append(":");
        }
        return sb.toString();
    }

    // Helper: converts hex text to bytes (two hex digits per byte).
    private static byte[] hexStringToByteArray(String s) {
        int len = s.length();
        byte[] data = new byte[len / 2];
        for (int i = 0; i < len; i += 2) {
            data[i / 2] = (byte) ((Character.digit(s.charAt(i), 16) << 4)
                                 + Character.digit(s.charAt(i+1), 16));
        }
        return data;
    }
}
