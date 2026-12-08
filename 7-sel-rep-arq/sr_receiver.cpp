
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
    server.sin_port = htons(5013);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(receiver, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(receiver);
        WSACleanup();
        return 1;
    }

    cout << "Selective Repeat receiver waiting...\n";

    const int totalFrames = 5;
    const int windowSize = 3;

    bool received[totalFrames] = {};
    string frames[totalFrames];

    int base = 0;
    bool firstLoss = true;

    while (base < totalFrames) {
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

        int sequence;

        try {
            sequence = stoi(message.substr(2, separator - 2));
        } catch (...) {
            cout << "Invalid sequence number\n";
            continue;
        }

        if (sequence < 0 || sequence >= totalFrames) {
            cout << "Invalid sequence number\n";
            continue;
        }

        if (sequence == 1 && firstLoss) {
            cout << "Frame 1 deliberately lost\n\n";
            firstLoss = false;
            continue;
        }

        if (sequence < base) {
            cout << "Duplicate frame received: " << sequence << endl;
        } else if (sequence >= base + windowSize) {
            cout << "Frame outside receiver window: " << sequence << endl;
            continue;
        } else if (!received[sequence]) {
            frames[sequence] = message.substr(separator + 1);
            received[sequence] = true;

            cout << "Frame received and buffered: "
                 << sequence << endl;
        } else {
            cout << "Duplicate frame received: " << sequence << endl;
        }

        string ack = "A|" + to_string(sequence);

        sendto(receiver, ack.c_str(), (int)ack.size(), 0,
               (sockaddr*)&sender, senderSize);

        cout << "ACK " << sequence << " sent\n";

        while (base < totalFrames && received[base]) {
            cout << "Frame delivered: " << frames[base] << endl;
            base++;
        }

        cout << "Next expected frame: " << base << "\n\n";
    }

    cout << "All frames delivered successfully\n";

    closesocket(receiver);
    WSACleanup();

    return 0;
}
