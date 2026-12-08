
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
    server.sin_port = htons(5011);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(receiver, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(receiver);
        WSACleanup();
        return 1;
    }

    cout << "Receiver waiting for frames...\n";

    int expected = 0;
    int receivedCount = 0;
    bool firstFrame = true;

    while (receivedCount < 5) {
        char buffer[100];
        sockaddr_in sender{};
        int senderSize = sizeof(sender);

        int n = recvfrom(receiver, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&sender, &senderSize);

        if (n <= 0)
            continue;

        buffer[n] = '\0';
        string message = buffer;

        if (message.size() < 3 || message[0] != 'D' || message[1] != '|') {
            cout << "Invalid frame received\n";
            continue;
        }

        int sequence = message[2] - '0';

        if (sequence != 0 && sequence != 1) {
            cout << "Invalid sequence number\n";
            continue;
        }

        if (sequence == expected) {
            cout << "Frame received: " << message.substr(4) << endl;
            cout << "Sequence number: " << sequence << endl;

            receivedCount++;
            expected = 1 - expected;

            if (firstFrame) {
                cout << "First ACK deliberately lost\n";
                firstFrame = false;
                continue;
            }
        } else {
            cout << "Duplicate frame received: " << sequence << endl;
            cout << "Sending ACK again\n";
        }

        string ack = "A|" + to_string(sequence);

        sendto(receiver, ack.c_str(), (int)ack.size(), 0,
               (sockaddr*)&sender, senderSize);

        cout << "ACK " << sequence << " sent\n\n";
    }

    cout << "All 5 frames received successfully\n";

    closesocket(receiver);
    WSACleanup();

    return 0;
}
