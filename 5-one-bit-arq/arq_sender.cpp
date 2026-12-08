
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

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
    receiver.sin_port = htons(5011);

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

    int sequence = 0;

    for (int i = 1; i <= 5; i++) {
        string frame = "D|" + to_string(sequence) + "|Frame " + to_string(i);
        bool acknowledged = false;

        while (!acknowledged) {
            cout << "Sending: " << frame << endl;

            sendto(sender, frame.c_str(), (int)frame.size(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            char buffer[100];
            sockaddr_in server{};
            int serverSize = sizeof(server);

            int n = recvfrom(sender, buffer, sizeof(buffer) - 1, 0,
                             (sockaddr*)&server, &serverSize);

            if (n == SOCKET_ERROR) {
                cout << "Timeout! Retransmitting frame...\n\n";
                continue;
            }

            buffer[n] = '\0';
            string ack = buffer;

            if (ack == "A|" + to_string(sequence)) {
                cout << "ACK " << sequence << " received\n\n";
                acknowledged = true;
                sequence = 1 - sequence;
            }
        }
    }

    cout << "All frames transmitted successfully\n";

    closesocket(sender);
    WSACleanup();

    return 0;
}
