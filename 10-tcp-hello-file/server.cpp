
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <cstdint>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool receiveAll(SOCKET s, char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = recv(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

bool receiveLine(SOCKET s, string& line) {
    line.clear();
    char ch;
    while (true) {
        int n = recv(s, &ch, 1, 0);
        if (n <= 0) return false;
        if (ch == '\n') return true;
        line += ch;
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5014);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));
    listen(serverSocket, 5);

    cout << "Server waiting for client..." << endl;

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);
    cout << "Client connected." << endl;

    string command;

    if (!receiveLine(clientSocket, command)) {
        cout << "Connection lost." << endl;
    }
    else if (command == "HELLO") {
        string message;
        if (receiveLine(clientSocket, message))
            cout << "Client says: " << message << endl;

        string reply = "Hello from server!";
        send(clientSocket, reply.c_str(), reply.size(), 0);
    }
    else if (command == "FILE") {
        uint32_t netSize;

        if (receiveAll(clientSocket, (char*)&netSize, sizeof(netSize))) {
            uint32_t fileSize = ntohl(netSize);
            ofstream file("received_file.bin", ios::binary);

            char buffer[4096];
            uint32_t received = 0;

            while (received < fileSize) {
                int chunk = (fileSize - received < sizeof(buffer)) ? fileSize - received : sizeof(buffer);

                if (!receiveAll(clientSocket, buffer, chunk)) break;

                file.write(buffer, chunk);
                received += chunk;
            }

            file.close();

            if (received == fileSize) {
                cout << "File received successfully." << endl;
                cout << "Saved as received_file.bin" << endl;
            }
            else {
                cout << "File transfer incomplete." << endl;
            }
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
