
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

bool sendAll(SOCKET s, const char* data, int size) {
    int total = 0;

    while (total < size) {
        int n = send(s, data + total, size - total, 0);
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
    server.sin_port = htons(5016);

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

    if (connect(clientSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server." << endl;
    cout << "1. Transfer Audio File" << endl;
    cout << "2. Transfer Video File" << endl;
    cout << "Enter choice: ";

    int choice;
    cin >> choice;

    if (choice != 1 && choice != 2) {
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

    string header = filename + "|" + to_string(fileSize) + "\n";

    if (!sendAll(clientSocket, header.c_str(), (int)header.size())) {
        cout << "Failed to send file information." << endl;
    }
    else {
        char buffer[4096];
        bool success = true;

        while (file) {
            file.read(buffer, sizeof(buffer));
            streamsize count = file.gcount();

            if (count > 0 && !sendAll(clientSocket, buffer, (int)count)) {
                success = false;
                break;
            }
        }

        if (success && file.eof())
            cout << "File sent successfully." << endl;
        else
            cout << "File transfer failed." << endl;
    }

    file.close();
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
