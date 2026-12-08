
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

bool sendFrame(SOCKET sender, sockaddr_in receiver, int sequence) {
    string frame = "D|" + to_string(sequence) +
                   "|Frame " + to_string(sequence);

    int result = sendto(sender, frame.c_str(), (int)frame.size(), 0,
                        (sockaddr*)&receiver, sizeof(receiver));

    if (result == SOCKET_ERROR)
        return false;

    cout << "Sending frame: " << sequence << endl;
    return true;
}

int main(int argc, char* argv[]) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sender = socket(AF_INET, SOCK_DGRAM, 0);

    if (sender == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(5012);

    const char* ip = "127.0.0.1";

    if (argc > 1)
        ip = argv[1];

    receiver.sin_addr.s_addr = inet_addr(ip);

    if (receiver.sin_addr.s_addr == INADDR_NONE) {
        cout << "Invalid IP address\n";
        closesocket(sender);
        WSACleanup();
        return 1;
    }

    DWORD timeout = 2000;

    setsockopt(sender, SOL_SOCKET, SO_RCVTIMEO,
               (char*)&timeout, sizeof(timeout));

    int totalFrames = 5;
    int windowSize = 3;
    int base = 0;
    int nextSequence = 0;

    while (base < totalFrames) {

        while (nextSequence < base + windowSize &&
               nextSequence < totalFrames) {

            if (!sendFrame(sender, receiver, nextSequence)) {
                cout << "Sending failed\n";
                closesocket(sender);
                WSACleanup();
                return 1;
            }

            nextSequence++;
        }

        char buffer[100];
        sockaddr_in server{};
        int serverSize = sizeof(server);

        int n = recvfrom(sender, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&server, &serverSize);

        if (n == SOCKET_ERROR) {
            cout << "\nTimeout! Go-Back-N retransmission\n";

            for (int i = base; i < nextSequence; i++)
                sendFrame(sender, receiver, i);

            cout << endl;
            continue;
        }

        buffer[n] = '\0';
        string ack = buffer;

        if (ack.rfind("A|", 0) == 0) {
            try {
                int ackNumber = stoi(ack.substr(2));

                if (ackNumber > base && ackNumber <= nextSequence) {
                    base = ackNumber;
                    cout << "Cumulative ACK received: "
                         << ackNumber << endl;
                }
            } catch (...) {
                cout << "Invalid ACK received\n";
            }
        }
    }

    cout << "\nAll frames transmitted successfully\n";

    closesocket(sender);
    WSACleanup();

    return 0;
}
