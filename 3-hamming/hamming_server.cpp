
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5009);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));
    listen(serverSocket, 1);

    cout << "Server waiting for client..." << endl;

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    char code[13];
    int received = 0;

    while (received < 12) {
        int n = recv(clientSocket, code + received, 12 - received, 0);
        if (n <= 0) {
            cout << "Receiving failed" << endl;
            closesocket(clientSocket);
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }
        received += n;
    }

    code[12] = '\0';

    cout << "Received Hamming code: " << code << endl;

    for (int i = 0; i < 12; i++) {
        if (code[i] != '0' && code[i] != '1') {
            cout << "Invalid data received" << endl;
            closesocket(clientSocket);
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }
    }

    int errorPosition;
    cout << "Enter error position to simulate (0 for no error): ";
    cin >> errorPosition;

    if (errorPosition >= 1 && errorPosition <= 12)
        code[errorPosition - 1] = (code[errorPosition - 1] == '0') ? '1' : '0';

    int syndrome = 0;

    for (int p = 1; p <= 8; p *= 2) {
        int parity = 0;

        for (int i = 1; i <= 12; i++) {
            if (i & p)
                parity ^= (code[i - 1] - '0');
        }

        if (parity)
            syndrome += p;
    }

    cout << "Syndrome: " << syndrome << endl;

    if (syndrome >= 1 && syndrome <= 12) {
        cout << "Error detected at position " << syndrome << endl;
        code[syndrome - 1] = (code[syndrome - 1] == '0') ? '1' : '0';
        cout << "Error corrected" << endl;
    } else if (syndrome == 0) {
        cout << "No error detected" << endl;
    } else {
        cout << "Error pattern cannot be corrected" << endl;
    }

    cout << "Corrected Hamming code: " << code << endl;

    int positions[] = {3, 5, 6, 7, 9, 10, 11, 12};
    string data = "";

    for (int p : positions)
        data += code[p - 1];

    int value = 0;
    for (char b : data)
        value = value * 2 + (b - '0');

    cout << "Recovered ASCII bits: " << data << endl;
    cout << "Recovered character: " << char(value) << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
