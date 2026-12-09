
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>
using namespace std;

unsigned int read16(const vector<unsigned int>& b, size_t p) {
    return (b[p] << 8) | b[p + 1];
}

unsigned long long read32(const vector<unsigned int>& b, size_t p) {
    return ((unsigned long long)b[p] << 24) |
           ((unsigned long long)b[p + 1] << 16) |
           ((unsigned long long)b[p + 2] << 8) |
           b[p + 3];
}

void printMac(const vector<unsigned int>& b, size_t p) {
    for (int i = 0; i < 6; i++) {
        if (i) cout << ":";
        cout << hex << setw(2) << setfill('0') << b[p + i];
    }
    cout << dec;
}

void printIPv6(const vector<unsigned int>& b, size_t p) {
    for (int i = 0; i < 16; i += 2) {
        if (i) cout << ":";
        cout << hex << setw(4) << setfill('0') << read16(b, p + i);
    }
    cout << dec;
}

bool parseHex(const string& input, vector<unsigned int>& bytes) {
    string token;
    stringstream ss(input);

    while (ss >> token) {
        string cleaned;
        for (char c : token) {
            if (isxdigit(static_cast<unsigned char>(c)))
                cleaned += c;
        }

        if (cleaned.empty() || cleaned.size() % 2 != 0)
            return false;

        for (size_t i = 0; i < cleaned.size(); i += 2) {
            try {
                bytes.push_back(stoul(cleaned.substr(i, 2), nullptr, 16));
            } catch (...) {
                return false;
            }
        }
    }

    return !bytes.empty();
}

void analyzeTransport(const vector<unsigned int>& b, size_t p,
                     unsigned int protocol) {
    if (protocol == 6) {
        if (b.size() < p + 20) {
            cout << "\nIncomplete TCP header.\n";
            return;
        }

        unsigned int headerLength = (b[p + 12] >> 4) * 4;
        if (headerLength < 20 || b.size() < p + headerLength) {
            cout << "\nInvalid TCP header.\n";
            return;
        }

        unsigned int flags = b[p + 13];

        cout << "\n========== TCP HEADER ==========\n";
        cout << "Source Port: " << read16(b, p);
        cout << "\nDestination Port: " << read16(b, p + 2);
        cout << "\nSequence Number: " << read32(b, p + 4);
        cout << "\nAcknowledgement Number: " << read32(b, p + 8);
        cout << "\nHeader Length: " << headerLength << " bytes";
        cout << "\nFlags: ";

        if (flags & 0x02) cout << "SYN ";
        if (flags & 0x10) cout << "ACK ";
        if (flags & 0x01) cout << "FIN ";
        if (flags & 0x04) cout << "RST ";
        if (flags & 0x08) cout << "PSH ";
        if (flags & 0x20) cout << "URG ";
        if (flags == 0) cout << "None";
        cout << "\n";

    } else if (protocol == 17) {
        if (b.size() < p + 8) {
            cout << "\nIncomplete UDP header.\n";
            return;
        }

        cout << "\n========== UDP HEADER ==========\n";
        cout << "Source Port: " << read16(b, p);
        cout << "\nDestination Port: " << read16(b, p + 2);
        cout << "\nUDP Length: " << read16(b, p + 4);
        cout << "\nChecksum: 0x" << hex << setw(4) << setfill('0')
             << read16(b, p + 6) << dec << "\n";

    } else {
        cout << "\nOther transport protocol: " << protocol << "\n";
    }
}

int main() {
    string input;
    vector<unsigned int> b;

    cout << "Enter captured Ethernet frame in hexadecimal:\n";
    getline(cin, input);

    if (!parseHex(input, b)) {
        cout << "Invalid hexadecimal input.\n";
        return 1;
    }

    if (b.size() < 14) {
        cout << "Incomplete Ethernet header.\n";
        return 1;
    }

    cout << "\n========== ETHERNET II HEADER ==========\n";
    cout << "Destination MAC: ";
    printMac(b, 0);
    cout << "\nSource MAC: ";
    printMac(b, 6);

    unsigned int etherType = read16(b, 12);
size_t ip = 14;

cout << "\nEtherType: 0x" << hex << setw(4) << setfill('0')
     << etherType << dec;

if (etherType == 0x8100 || etherType == 0x88A8) {
    if (b.size() < 18) {
        cout << "\nIncomplete VLAN header.\n";
        return 1;
    }

    unsigned int vlanID = read16(b, 14) & 0x0FFF;
    cout << "\nVLAN ID: " << vlanID;

    etherType = read16(b, 16);
    ip = 18;

    cout << "\nInner EtherType: 0x"
         << hex << setw(4) << setfill('0')
         << etherType << dec << "\n";
} else {
    cout << "\n";
}

    if (etherType == 0x0800) {
        if (b.size() < ip + 20) {
            cout << "Incomplete IPv4 header.\n";
            return 1;
        }

        unsigned int version = b[ip] >> 4;
        unsigned int headerLength = (b[ip] & 0x0F) * 4;

        if (version != 4 || headerLength < 20 ||
            b.size() < ip + headerLength) {
            cout << "Invalid IPv4 header.\n";
            return 1;
        }

        unsigned int protocol = b[ip + 9];

        cout << "\n========== IPv4 HEADER ==========\n";
        cout << "Version: " << version;
        cout << "\nHeader Length: " << headerLength << " bytes";
        cout << "\nTotal Length: " << read16(b, ip + 2);
        cout << "\nTTL: " << b[ip + 8];
        cout << "\nProtocol: " << protocol;
        cout << "\nSource IP: "
             << b[ip + 12] << "." << b[ip + 13] << "."
             << b[ip + 14] << "." << b[ip + 15];
        cout << "\nDestination IP: "
             << b[ip + 16] << "." << b[ip + 17] << "."
             << b[ip + 18] << "." << b[ip + 19] << "\n";

        analyzeTransport(b, ip + headerLength, protocol);

    } else if (etherType == 0x86DD) {
        if (b.size() < ip + 40) {
            cout << "Incomplete IPv6 header.\n";
            return 1;
        }

        unsigned int version = b[ip] >> 4;
        if (version != 6) {
            cout << "Invalid IPv6 header.\n";
            return 1;
        }

        unsigned int payloadLength = read16(b, ip + 4);
        unsigned int nextHeader = b[ip + 6];
        unsigned int hopLimit = b[ip + 7];

        cout << "\n========== IPv6 HEADER ==========\n";
        cout << "Version: " << version;
        cout << "\nTraffic Class: "
             << ((b[ip] & 0x0F) << 4 | (b[ip + 1] >> 4));
        cout << "\nPayload Length: " << payloadLength;
        cout << "\nNext Header: " << nextHeader;
        cout << "\nHop Limit: " << hopLimit;
        cout << "\nSource IP: ";
        printIPv6(b, ip + 8);
        cout << "\nDestination IP: ";
        printIPv6(b, ip + 24);
        cout << "\n";

        size_t transport = ip + 40;

        if (nextHeader == 0 || nextHeader == 43 ||
            nextHeader == 60 || nextHeader == 44) {
            cout << "\nIPv6 extension header detected. "
                 << "This version does not decode extension headers.\n";
            return 0;
        }

        analyzeTransport(b, transport, nextHeader);

    } else {
        cout << "\nUnsupported Ethernet protocol.\n";
        return 0;
    }

    cout << "\nPacket analysis completed.\n";
    return 0;
}
