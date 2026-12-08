
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <winsock2.h>
using namespace std;

bool receiveAll(SOCKET s, char* data, int size) {
    int total = 0;

    while (total < size) {
        int n = recv(s, data + total, size - total, 0);
        if (n <= 0) return false;
        total += n;
    }

    return true;
}

bool receiveLine(SOCKET s, string& message) {
    message.clear();
    char ch;

    while (true) {
        int n = recv(s, &ch, 1, 0);
        if (n <= 0) return false;
        if (ch == '\n') return true;
        message += ch;
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5016);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));
    listen(serverSocket, 5);

    cout << "File server waiting for client..." << endl;

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);
    cout << "Client connected." << endl;

    string header;

    if (receiveLine(clientSocket, header)) {
        size_t separator = header.find('|');

        if (separator != string::npos) {
            string filename = header.substr(0, separator);
            unsigned long long fileSize = stoull(header.substr(separator + 1));

            if (filename.empty() || filename == "." || filename == ".." ||
                filename.find('/') != string::npos ||
                filename.find('\\') != string::npos) {
                cout << "Invalid filename." << endl;
            }
            else {
                string outputName = "received_" + filename;
                ofstream file(outputName, ios::binary);

                if (file) {
                    char buffer[4096];
                    unsigned long long received = 0;
                    bool success = true;

                    while (received < fileSize) {
                        int chunk = (fileSize - received < sizeof(buffer))
                            ? (int)(fileSize - received)
                            : sizeof(buffer);

                        if (!receiveAll(clientSocket, buffer, chunk)) {
                            success = false;
                            break;
                        }

                        file.write(buffer, chunk);
                        received += chunk;
                    }

                    file.close();

                    if (success && received == fileSize) {
                        cout << "File received successfully." << endl;
                        cout << "Saved as: " << outputName << endl;
                    }
                    else {
                        cout << "File transfer incomplete." << endl;
                    }
                }
                else {
                    cout << "Unable to create output file." << endl;
                }
            }
        }
        else {
            cout << "Invalid file information." << endl;
        }
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
