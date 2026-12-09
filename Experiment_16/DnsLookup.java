// Experiment 16: DNS Lookup Program
//
// Problem Statement:
// To develop a program that resolves a domain name to its IP address and performs reverse lookup from an IP
// address to a hostname.
// File: DnsLookup.java
//
// BEGINNER NOTES:
// DNS (Domain Name System) turns names like google.com into IP addresses and back. No server is needed here;
// Java asks your computer's DNS resolver. An internet connection is required.
// Run: javac DnsLookup.java then java DnsLookup, choose 1 and type google.com, or choose 2 and type 8.8.8.8.

// InetAddress represents an IP address and can ask DNS for lookups.
import java.net.InetAddress;
// Exception thrown when a name or IP cannot be resolved.
import java.net.UnknownHostException;
// Scanner reads keyboard input.
import java.util.Scanner;

// DNS utility: forward lookup (name -> IP) and reverse lookup (IP -> name).
public class DnsLookup {

    // Program starts here.
    public static void main(String[] args) {
        // Keyboard reader.
        Scanner scanner = new Scanner(System.in);
        System.out.println("=============================================");
        System.out.println("          DOMAIN NAME SYSTEM (DNS) UTILITY   ");
        System.out.println("=============================================");

        // Menu loop: repeat until the user chooses Exit.
        while (true) {
            System.out.println("\nSelect an option:");
            System.out.println("1. Forward Lookup (Domain Name -> IP Address)");
            System.out.println("2. Reverse Lookup (IP Address -> Domain Name)");
            System.out.println("3. Exit");
            System.out.print("Enter choice (1-3): ");

            // Read the user's menu choice.
            String choice = scanner.nextLine().trim();

            // Exit option: leave the loop.
            if (choice.equals("3") || choice.equalsIgnoreCase("exit")) {
                System.out.println("Exiting DNS Utility. Goodbye!");
                break;
            }

            // Run the chosen option.
            switch (choice) {
                // Forward lookup: ask for a domain name such as google.com.
                case "1":
                    System.out.print("Enter URL / Domain Name (e.g., google.com): ");
                    String domain = scanner.nextLine().trim();
                    // Resolve the domain to IP address(es).
                    resolveDomainToIp(domain);
                    break;

                // Reverse lookup: ask for an IP address such as 8.8.8.8.
                case "2":
                    System.out.print("Enter IP Address (e.g., 8.8.8.8): ");
                    String ipStr = scanner.nextLine().trim();
                    // Resolve the IP to a host name.
                    resolveIpToDomain(ipStr);
                    break;

                // Any other input is invalid.
                default:
                    System.out.println("Invalid selection. Please enter 1, 2, or 3.");
                    break;
            }
            System.out.println("---------------------------------------------");
        }
        scanner.close();
    }

    // Task 1: Convert Domain / URL -> IP Address (Forward Lookup)
    // Forward lookup: the computer sends a DNS query to its DNS server and gets the IP address(es).
    private static void resolveDomainToIp(String domain) {
        try {
            System.out.println("Resolving...");
            // Fetches all associated IP addresses for the given domain name
            // getAllByName asks DNS and returns ALL addresses (a site can have several).
            InetAddress[] addresses = InetAddress.getAllByName(domain);

            System.out.println("\n[Result] IP Addresses associated with '" + domain + "':");
            // Print each address.
            for (InetAddress addr : addresses) {
                System.out.println(" -> " + addr.getHostAddress());
            }
        // DNS could not find the name: wrong name or no internet.
        } catch (UnknownHostException e) {
            System.out.println("\n[Error] Unable to resolve host domain: " + domain);
            System.out.println("Please check if the URL is correct or if you are connected to the Internet.");
        }

    }

    // Task 2: Convert IP Address -> Domain Name / Host (Reverse Lookup)
    // Reverse lookup: asks DNS (PTR record) which host name belongs to the IP.
    private static void resolveIpToDomain(String ipStr) {
        try {
            System.out.println("Resolving...");
            // Converts the string format IP into a structural byte network address
            // Convert the IP text into an address object.
            InetAddress addr = InetAddress.getByName(ipStr);

            // Reaches out to the DNS server to reverse resolve the domain map name
            // getHostName() performs the reverse DNS query.
            String hostName = addr.getHostName();

            // If hostName matches the input IP string, it means no inverse map entry exists
            // If the answer is the same as the input, no reverse record exists.
            if (hostName.equals(ipStr)) {
                System.out.println("\n[Result] No registered domain name found for IP: " + ipStr);
            } else {
                System.out.println("\n[Result] Canonical Domain Name for IP '" + ipStr + "':");
                System.out.println(" -> " + hostName);
            }
        // The text was not a valid IP address.
        } catch (UnknownHostException e) {
            System.out.println("\n[Error] Invalid IP address format provided: " + ipStr);
        } catch (Exception e) {
            System.out.println("\n[Error] An error occurred during reverse mapping: " + e.getMessage());
        }
    }
}
