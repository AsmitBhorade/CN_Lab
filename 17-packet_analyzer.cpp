
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
using namespace std;

int main() {
    cout << "Enter Ethernet frame bytes in hexadecimal, separated by spaces:\n";

    vector<unsigned int> frame;
    string byte;

    while (cin >> byte) {
        try {
            unsigned long value = stoul(byte, nullptr, 16);

            if (value > 255) {
                cout << "Invalid hex byte.\n";
                return 1;
            }

            frame.push_back(value);
        }
        catch (...) {
            cout << "Invalid hex byte.\n";
            return 1;
        }
    }

    if (frame.size() < 14) {
        cout << "Incomplete Ethernet header.\n";
        return 1;
    }

    auto mac = [&](int start) {
        for (int i = start; i < start + 6; i++) {
            cout << (i == start ? "" : ":")
                 << hex << setw(2) << setfill('0') << frame[i];
        }
        cout << dec;
    };

    cout << "\nEthernet Source: ";
    mac(6);

    cout << "\nEthernet Destination: ";
    mac(0);

    unsigned int type = frame[12] * 256 + frame[13];

    cout << "\nEtherType: 0x" << hex << setw(4)
         << setfill('0') << type << dec << endl;

    if (type != 0x0800) {
        cout << "Not an IPv4 frame.\n";
        return 0;
    }

    size_t ip = 14;

    if (frame.size() < ip + 20) {
        cout << "Incomplete IPv4 header.\n";
        return 1;
    }

    size_t ipLength = (frame[ip] & 15) * 4;

    if ((frame[ip] >> 4) != 4 || ipLength < 20 ||
        frame.size() < ip + ipLength) {
        cout << "Invalid IPv4 header.\n";
        return 1;
    }

    cout << "IP Source: "
         << frame[ip + 12] << "."
         << frame[ip + 13] << "."
         << frame[ip + 14] << "."
         << frame[ip + 15] << endl;

    cout << "IP Destination: "
         << frame[ip + 16] << "."
         << frame[ip + 17] << "."
         << frame[ip + 18] << "."
         << frame[ip + 19] << endl;

    unsigned int protocol = frame[ip + 9];
    size_t offset = ip + ipLength;

    if (protocol == 6)
        cout << "Transport Protocol: TCP\n";
    else if (protocol == 17)
        cout << "Transport Protocol: UDP\n";
    else {
        cout << "IP Protocol Number: " << protocol << endl;
        return 0;
    }

    if (frame.size() < offset + 4) {
        cout << "Incomplete transport header.\n";
        return 1;
    }

    unsigned int sourcePort =
        frame[offset] * 256 + frame[offset + 1];

    unsigned int destinationPort =
        frame[offset + 2] * 256 + frame[offset + 3];

    cout << "Source Port: " << sourcePort << endl;
    cout << "Destination Port: " << destinationPort << endl;

    return 0;
}
