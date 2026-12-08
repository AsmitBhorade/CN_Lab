
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool sendAll(SOCKET s, const char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = send(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

bool receiveAll(SOCKET s, char* data, int size) {
    int total = 0;
    while (total < size) {
        int n = recv(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5014);

    string ip;
    cout << "Enter server IP address: ";
    cin >> ip;

    server.sin_addr.s_addr = inet_addr(ip.c_str());

    if (connect(clientSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server." << endl;
    cout << "1. Say Hello" << endl;
    cout << "2. Transfer File" << endl;
    cout << "Enter choice: ";

    int choice;
    cin >> choice;

    if (choice == 1) {
        string command = "HELLO\n";
        sendAll(clientSocket, command.c_str(), command.size());

        string message;
        cout << "Enter message: ";
        cin.ignore();
        getline(cin, message);

        message += "\n";
        sendAll(clientSocket, message.c_str(), message.size());

        char buffer[1024] = {};
        int n = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);

        if (n > 0)
            cout << "Server says: " << buffer << endl;
    }
    else if (choice == 2) {
        string path;
        cout << "Enter file path: ";
        cin >> path;

        ifstream file(path, ios::binary | ios::ate);

        if (!file) {
            cout << "Cannot open file." << endl;
        }
        else {
            streamsize size = file.tellg();

            if (size < 0 || static_cast<uint64_t>(size) > UINT32_MAX) {
                cout << "File is too large." << endl;
            }
            else {
                file.seekg(0, ios::beg);

                string command = "FILE\n";
                sendAll(clientSocket, command.c_str(), command.size());

                uint32_t netSize = htonl(static_cast<uint32_t>(size));
                sendAll(clientSocket, (char*)&netSize, sizeof(netSize));

                char buffer[4096];
                while (file) {
                    file.read(buffer, sizeof(buffer));
                    streamsize count = file.gcount();

                    if (count > 0 && !sendAll(clientSocket, buffer, (int)count)) {
                        cout << "Transfer failed." << endl;
                        break;
                    }
                }

                if (file.eof())
                    cout << "File sent successfully." << endl;
            }
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
