
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET receiver = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5012);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(receiver, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(receiver);
        WSACleanup();
        return 1;
    }

    cout << "Go-Back-N receiver waiting for frames...\n";

    int expected = 0;
    bool firstLoss = true;

    while (expected < 5) {
        char buffer[200];
        sockaddr_in sender{};
        int senderSize = sizeof(sender);

        int n = recvfrom(receiver, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&sender, &senderSize);

        if (n <= 0)
            continue;

        buffer[n] = '\0';
        string message = buffer;

        if (message.rfind("D|", 0) != 0) {
            cout << "Invalid frame\n";
            continue;
        }

        size_t separator = message.find('|', 2);

        if (separator == string::npos) {
            cout << "Invalid frame\n";
            continue;
        }

        int sequence = -1;

        try {
            sequence = stoi(message.substr(2, separator - 2));
        } catch (...) {
            cout << "Invalid sequence number\n";
            continue;
        }

        if (sequence < 0 || sequence >= 5) {
            cout << "Invalid sequence number\n";
            continue;
        }

        if (sequence == 1 && firstLoss) {
            cout << "Frame 1 deliberately lost\n\n";
            firstLoss = false;
            continue;
        }

        if (sequence == expected) {
            cout << "Frame received: " << message.substr(separator + 1) << endl;
            expected++;
            cout << "Next expected frame: " << expected << endl;
        } else if (sequence < expected) {
            cout << "Duplicate frame received: " << sequence << endl;
        } else {
            cout << "Out-of-order frame discarded: " << sequence << endl;
        }

        string ack = "A|" + to_string(expected);

        sendto(receiver, ack.c_str(), (int)ack.size(), 0,
               (sockaddr*)&sender, senderSize);

        cout << "Cumulative ACK sent: " << expected << "\n\n";
    }

    cout << "All frames received successfully\n";

    closesocket(receiver);
    WSACleanup();

    return 0;
}
