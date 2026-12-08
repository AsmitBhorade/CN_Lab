
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
using namespace std;

bool sendAndWaitAck(SOCKET s, sockaddr_in server, int serverLen,
                    const char* packet, int packetSize, uint32_t expected) {
    char ack[100];

    for (int attempt = 0; attempt < 10; attempt++) {
        sendto(s, packet, packetSize, 0,
               (sockaddr*)&server, serverLen);

        int n = recvfrom(s, ack, sizeof(ack), 0, NULL, NULL);

        if (n == 5 && ack[0] == 'A') {
            uint32_t netSeq;
            memcpy(&netSeq, ack + 1, 4);

            if (ntohl(netSeq) == expected)
                return true;
        }
    }

    return false;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    DWORD timeout = 1000;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5017);

    string ip;
    cout << "Enter server IP address: ";
    cin >> ip;

    server.sin_addr.s_addr = inet_addr(ip.c_str());

    if (server.sin_addr.s_addr == INADDR_NONE) {
        cout << "Invalid IP address." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "1. Script File" << endl;
    cout << "2. Text File" << endl;
    cout << "3. Audio File" << endl;
    cout << "4. Video File" << endl;
    cout << "Enter choice: ";

    int choice;
    cin >> choice;

    if (choice < 1 || choice > 4) {
        cout << "Invalid choice." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string path;
    cout << "Enter file path: ";
    cin >> ws;
    getline(cin, path);

    ifstream file(path, ios::binary | ios::ate);

    if (!file) {
        cout << "Cannot open file." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    unsigned long long fileSize = (unsigned long long)file.tellg();
    file.seekg(0, ios::beg);

    size_t position = path.find_last_of("/\\");
    string filename = (position == string::npos)
        ? path : path.substr(position + 1);

    if (filename.find('|') != string::npos) {
        cout << "Filename cannot contain |." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string header = "F" + filename + "|" + to_string(fileSize);

    if (!sendAndWaitAck(clientSocket, server, sizeof(server),
                        header.c_str(), (int)header.size(), UINT32_MAX)) {
        cout << "Server did not acknowledge file information." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    char packet[1005];
    uint32_t seq = 0;
    unsigned long long sent = 0;
    bool success = true;

    while (sent < fileSize) {
        int chunk = (fileSize - sent < 1000)
            ? (int)(fileSize - sent) : 1000;

        file.read(packet + 5, chunk);

        if (file.gcount() != chunk) {
            success = false;
            break;
        }

        packet[0] = 'D';
        uint32_t netSeq = htonl(seq);
        memcpy(packet + 1, &netSeq, 4);

        if (!sendAndWaitAck(clientSocket, server, sizeof(server),
                            packet, chunk + 5, seq)) {
            success = false;
            break;
        }

        sent += chunk;
        seq++;
    }

    if (success) {
        char endPacket[5];
        endPacket[0] = 'E';

        uint32_t netSeq = htonl(seq);
        memcpy(endPacket + 1, &netSeq, 4);

        success = sendAndWaitAck(clientSocket, server, sizeof(server),
                                 endPacket, 5, seq);
    }

    if (success)
        cout << "File sent successfully." << endl;
    else
        cout << "File transfer failed." << endl;

    file.close();
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
