// Experiment 17: Analysis of Ethernet, IP, TCP, and UDP Packet Formats Using Wireshark
//
// Problem Statement:
// To capture and analyze Ethernet, IP, TCP, and UDP packet formats using Wireshark and identify important
// protocol header fields.
// File: PacketAnalyzer.cpp
//
// BEGINNER NOTES:
// This program decodes a packet by hand. Packet layers (outside to inside): Ethernet (14 bytes) -> IP (20 bytes IPv4) -> TCP/UDP -> data.
// It prints the important header fields (MAC addresses, EtherType, IP addresses, TTL, ports, sequence numbers).
// No network and no sockets are used: the packet is just a string of hex digits (2 hex digits = 1 byte).
//
// HOW TO COMPILE (PowerShell / VS Code terminal, inside this folder):
//     g++ PacketAnalyzer.cpp -o PacketAnalyzer.exe
// HOW TO RUN:
//     Built-in sample packet:      .\PacketAnalyzer.exe
//     Your own packet (hex copied from Wireshark: right-click packet > Copy > ...as a Hex Stream):
//                                  .\PacketAnalyzer.exe "000c296bf423..."

#include <iostream>   // cout
#include <string>     // string
#include <vector>     // vector (the packet is a list of bytes)
#include <cstdio>     // printf / snprintf
#include <cstdlib>     // strtol
#include <cctype>     // isxdigit, isspace
using namespace std;

typedef unsigned char byte_t;   // one byte, 0-255 (unsigned so no sign problems)

// Helper: joins two bytes into one 16-bit number. (hi << 8) | lo  e.g. 0x08 and 0x00 -> 0x0800.
int read16(const vector<byte_t>& p, size_t off) {
    return (p[off] << 8) | p[off + 1];
}

// Helper: joins four bytes into one 32-bit unsigned number (used for TCP sequence numbers).
unsigned long read32(const vector<byte_t>& p, size_t off) {
    return ((unsigned long)p[off] << 24) | ((unsigned long)p[off + 1] << 16) |
           ((unsigned long)p[off + 2] << 8) | (unsigned long)p[off + 3];
}

// Helper: turns 4 bytes into dotted text like 127.0.0.1.
string getIpAddressv4(const vector<byte_t>& b, size_t off) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d.%d.%d.%d", b[off], b[off + 1], b[off + 2], b[off + 3]);
    return buf;
}

// Helper: turns 16 bytes into IPv6 text (groups of 4 hex digits).
string getIpAddressv6(const vector<byte_t>& b, size_t off) {
    string s;
    char buf[8];
    for (int i = 0; i < 16; i += 2) {
        snprintf(buf, sizeof(buf), "%02x%02x", b[off + i], b[off + i + 1]);
        s += buf;
        if (i < 14) s += ":";
    }
    return s;
}

// Helper: turns 6 bytes into a MAC address like 00:0c:29:6b:f4:23.
string getMacAddress(const vector<byte_t>& b, size_t off) {
    string s;
    char buf[8];
    for (int i = 0; i < 6; i++) {
        snprintf(buf, sizeof(buf), "%02x", b[off + i]);
        s += buf;
        if (i < 5) s += ":";
    }
    return s;
}

// Helper: converts hex text to bytes (two hex digits per byte). Returns false if the text is not valid hex.
bool hexStringToBytes(const string& s, vector<byte_t>& out) {
    if (s.size() % 2 != 0 || s.empty()) return false;
    for (size_t i = 0; i < s.size(); i += 2) {
        if (!isxdigit((unsigned char)s[i]) || !isxdigit((unsigned char)s[i + 1])) return false;
        string pair = s.substr(i, 2);
        out.push_back((byte_t)strtol(pair.c_str(), NULL, 16));   // "4f" -> 79
    }
    return true;
}

// Decodes the TCP or UDP header. 'offset' = where it starts in the packet.
void parseTransportLayer(const vector<byte_t>& packet, size_t offset, int protocol) {
    // Safety: make sure the packet is long enough for the fixed part of the header.
    if (offset + 8 > packet.size() || (protocol == 6 && offset + 13 > packet.size())) {
        cout << "\n(Packet too short for the TCP/UDP header)" << endl;
        return;
    }
    // UDP: header is only 8 bytes (source port, destination port, length, checksum).
    if (protocol == 17) {
        cout << "\n[3 & 4] USER DATAGRAM PROTOCOL (UDP) LAYER DETAILS" << endl;
        int srcPort  = read16(packet, offset);       // first 2 bytes: source port
        int destPort = read16(packet, offset + 2);   // next 2 bytes: destination port
        int udpLength = read16(packet, offset + 4);  // next 2 bytes: UDP length (header + data)

        cout << " -> Source Port     : " << srcPort << endl;
        cout << " -> Destination Port: " << destPort << endl;
        cout << " -> UDP Length      : " << udpLength << " bytes" << endl;

    // TCP header (20 bytes or more).
    } else if (protocol == 6) {
        cout << "\n[3 & 4] TRANSMISSION CONTROL PROTOCOL (TCP) LAYER DETAILS" << endl;
        int srcPort  = read16(packet, offset);
        int destPort = read16(packet, offset + 2);
        unsigned long seqNumber = read32(packet, offset + 4);   // bytes 4-7: sequence number
        unsigned long ackNumber = read32(packet, offset + 8);   // bytes 8-11: acknowledgement number
        // Upper 4 bits of byte 12 = TCP header length in 32-bit words (multiply by 4).
        int tcpHeaderLength = ((packet[offset + 12] >> 4) & 0x0F) * 4;

        cout << " -> Source Port     : " << srcPort << endl;
        cout << " -> Destination Port: " << destPort << endl;
        cout << " -> Sequence Number : " << seqNumber << endl;
        cout << " -> Ack Number      : " << ackNumber << endl;
        cout << " -> Header Length   : " << tcpHeaderLength << " bytes" << endl;
    }
}

// Decodes the IPv4 header (20 bytes or more).
void parseIPv4(const vector<byte_t>& packet, size_t offset) {
    if (offset + 20 > packet.size()) {
        cout << "\n(Packet too short for the IPv4 header)" << endl;
        return;
    }
    cout << "\n INTERNET PROTOCOL (IP) LAYER DETAILS" << endl;
    int version = (packet[offset] >> 4) & 0x0F;          // first 4 bits = IP version (4)
    int ipHeaderLength = (packet[offset] & 0x0F) * 4;    // next 4 bits = header length in 32-bit words, x4 = bytes
    int totalLength = read16(packet, offset + 2);        // bytes 2-3: total length (header + data)
    int ttl = packet[offset + 8];                        // byte 8: Time To Live
    int protocol = packet[offset + 9];                   // byte 9: protocol number (6 = TCP, 17 = UDP)
    string srcIp  = getIpAddressv4(packet, offset + 12); // bytes 12-15: source IP
    string destIp = getIpAddressv4(packet, offset + 16); // bytes 16-19: destination IP

    cout << " -> IP Version      : IPv" << version << endl;
    cout << " -> Header Length   : " << ipHeaderLength << " bytes" << endl;
    cout << " -> Total Length    : " << totalLength << " bytes" << endl;
    cout << " -> Time To Live    : " << ttl << endl;
    cout << " -> Next Protocol   : " << protocol << " ";

    // Name the protocol for display.
    if (protocol == 6) cout << "(TCP)" << endl;
    else if (protocol == 17) cout << "(UDP)" << endl;
    else cout << "(Other)" << endl;

    cout << " -> Source IP       : " << srcIp << endl;
    cout << " -> Destination IP  : " << destIp << endl;

    // The TCP/UDP header starts right after the IP header.
    parseTransportLayer(packet, offset + ipHeaderLength, protocol);
}

// Decodes the fixed 40-byte IPv6 header.
void parseIPv6(const vector<byte_t>& packet, size_t offset) {
    if (offset + 40 > packet.size()) {
        cout << "\n(Packet too short for the IPv6 header)" << endl;
        return;
    }
    cout << "\n INTERNET PROTOCOL (IP) LAYER DETAILS" << endl;
    int version = (packet[offset] >> 4) & 0x0F;
    int payloadLength = read16(packet, offset + 4);   // bytes 4-5: length of data after the IPv6 header
    int nextHeader = packet[offset + 6];              // byte 6: what comes next (6 = TCP, 17 = UDP)
    int hopLimit = packet[offset + 7];                // byte 7: hop limit = the IPv6 version of TTL
    string srcIp  = getIpAddressv6(packet, offset + 8);    // bytes 8-23: source address (16 bytes)
    string destIp = getIpAddressv6(packet, offset + 24);   // bytes 24-39: destination address

    cout << " -> IP Version      : IPv" << version << endl;
    cout << " -> Payload Length  : " << payloadLength << " bytes" << endl;
    cout << " -> Next Header     : " << nextHeader << " ";
    if (nextHeader == 6) cout << "(TCP)" << endl;
    else if (nextHeader == 17) cout << "(UDP)" << endl;
    else cout << "(Other)" << endl;

    cout << " -> Hop Limit       : " << hopLimit << endl;
    cout << " -> Source IP       : " << srcIp << endl;
    cout << " -> Destination IP  : " << destIp << endl;

    // The IPv6 header is always 40 bytes, so TCP/UDP starts 40 bytes later.
    parseTransportLayer(packet, offset + 40, nextHeader);
}

// Decodes layer by layer: Ethernet first, then IP, then TCP/UDP.
void parsePacket(const vector<byte_t>& packet) {
    cout << "\n=============================================" << endl;
    cout << "        WIRESHARK PACKET ANALYSIS REPORT     " << endl;
    cout << "=============================================" << endl;

    if (packet.size() < 14) {
        cout << "Packet too short: an Ethernet header needs 14 bytes." << endl;
        return;
    }

    // 'offset' = position (byte number) in the packet where the next header starts.
    size_t offset = 0;

    // 1. DATA LINK LAYER: ETHERNET II
    cout << "\n ETHERNET II LAYER DETAILS" << endl;
    string destMac = getMacAddress(packet, offset);        // bytes 0-5: destination MAC
    string srcMac  = getMacAddress(packet, offset + 6);    // bytes 6-11: source MAC
    // Bytes 12-13: EtherType says which protocol is inside (0x0800 = IPv4, 0x86DD = IPv6, 0x8100 = VLAN tag).
    int etherType = read16(packet, offset + 12);

    cout << " -> Destination MAC : " << destMac << endl;
    cout << " -> Source MAC      : " << srcMac << endl;
    printf(" -> EtherType       : 0x%04X ", etherType);
    fflush(stdout);

    // The Ethernet header is 14 bytes long, so move forward by 14.
    offset += 14;

    // VLAN-tagged frame: a 4-byte 802.1Q tag sits before the real EtherType.
    if (etherType == 0x8100 && offset + 4 <= packet.size()) {
        cout << "(802.1Q VLAN Tagged)" << endl;
        etherType = read16(packet, offset + 2);   // the real EtherType follows the VLAN tag
        printf(" -> Real EtherType  : 0x%04X ", etherType);
        fflush(stdout);
        offset += 4;
    }

    if (etherType == 0x0800) {            // IPv4 packet inside
        cout << "(IPv4 Protocol)" << endl;
        parseIPv4(packet, offset);
    } else if (etherType == 0x86DD) {     // IPv6 packet inside
        cout << "(IPv6 Protocol)" << endl;
        parseIPv6(packet, offset);
    } else {
        cout << "(Other / Unsupported Protocol Layer)" << endl;
    }
    cout << "=============================================\n" << endl;
}

// Program starts here.
int main(int argc, char* argv[]) {
    // The packet as hex text: every 2 hex characters = 1 byte.
    string hexFrame;

    // If you passed a hex string on the command line, use it.
    if (argc > 1) {
        // Remove spaces, ':' and '+' characters so only hex digits remain.
        for (int i = 1; i < argc; i++) {
            for (const char* c = argv[i]; *c; c++) {
                if (!isspace((unsigned char)*c) && *c != ':' && *c != '+') hexFrame += *c;
            }
        }
        cout << "Analyzing packet provided from terminal input..." << endl;
    // No argument: use the built-in sample packet below.
    } else {
        // Sample frame (a UDP packet). Start of the hex = Ethernet header, then IP header, then UDP header, then data.
        hexFrame =
"000c296bf423000c293cf21108004500002b0001000040117cc47f0000017f000001138913890017aaaa48454c4c4f";
        cout << "No terminal argument detected. Analyzing default sample packet..." << endl;
    }

    // Convert the hex text to bytes and decode it; show an error if the text is not valid hex.
    vector<byte_t> packet;
    if (!hexStringToBytes(hexFrame, packet)) {
        cout << "Error parsing packet frame. Ensure your hex string is a valid sequence." << endl;
        return 1;
    }
    parsePacket(packet);
    return 0;
}
