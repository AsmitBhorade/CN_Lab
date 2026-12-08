
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <cstring>
#include <winsock2.h>
#include <cstdint>
using namespace std;

void sendAck(SOCKET s, sockaddr_in client, int len, uint32_t seq) {
    char ack[5];
    ack[0] = 'A';
    uint32_t value = htonl(seq);
    memcpy(ack + 1, &value, 4);
    sendto(s, ack, 5, 0, (sockaddr*)&client, len);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5017);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));

    cout << "UDP server waiting for file..." << endl;

    char buffer[1500];
    sockaddr_in client;
    int clientLen = sizeof(client);

    int n = recvfrom(serverSocket, buffer, sizeof(buffer), 0,
                     (sockaddr*)&client, &clientLen);

    if (n <= 0 || buffer[0] != 'F') {
        cout << "Invalid file information." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string header(buffer + 1, n - 1);
    size_t separator = header.find('|');

    if (separator == string::npos) {
        cout << "Invalid file information." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string filename = header.substr(0, separator);
    unsigned long long fileSize;

    try {
        fileSize = stoull(header.substr(separator + 1));
    }
    catch (...) {
        cout << "Invalid file size." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (filename.empty() || filename == "." || filename == ".." ||
        filename.find('/') != string::npos ||
        filename.find('\\') != string::npos ||
        filename.find('|') != string::npos) {
        cout << "Invalid filename." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string outputName = "received_" + filename;
    ofstream file(outputName, ios::binary);

    if (!file) {
        cout << "Cannot create output file." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    sendAck(serverSocket, client, clientLen, UINT32_MAX);

    cout << "Receiving: " << filename << endl;

    uint32_t expected = 0;
    unsigned long long received = 0;
    bool completed = false;

    while (true) {
        clientLen = sizeof(client);

        n = recvfrom(serverSocket, buffer, sizeof(buffer), 0,
                     (sockaddr*)&client, &clientLen);

        if (n < 5) continue;

        uint32_t netSeq;
        memcpy(&netSeq, buffer + 1, 4);
        uint32_t seq = ntohl(netSeq);

        if (buffer[0] == 'D') {
            if (seq == expected) {
                int dataSize = n - 5;
                file.write(buffer + 5, dataSize);
                received += dataSize;
                sendAck(serverSocket, client, clientLen, seq);
                expected++;
            }
            else if (seq < expected) {
                sendAck(serverSocket, client, clientLen, seq);
            }
        }
        else if (buffer[0] == 'E' && seq == expected) {
            sendAck(serverSocket, client, clientLen, seq);
            completed = true;
            break;
        }
    }

    file.close();

    if (completed && received == fileSize) {
        cout << "File received successfully." << endl;
        cout << "Saved as: " << outputName << endl;
    }
    else {
        cout << "File transfer incomplete." << endl;
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
