
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32")

int main(int argc, char* argv[]) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5009);

    const char* ip = "127.0.0.1";

    if (argc > 1)
        ip = argv[1];

    server.sin_addr.s_addr = inet_addr(ip);

    if (connect(clientSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    char ch;
    cout << "Enter an ASCII character: ";
    cin >> ch;

    unsigned char value = static_cast<unsigned char>(ch);
    string bits = "";

    for (int i = 7; i >= 0; i--)
        bits += ((value >> i) & 1) ? '1' : '0';

    int code[13] = {0};
    int positions[] = {3, 5, 6, 7, 9, 10, 11, 12};

    for (int i = 0; i < 8; i++)
        code[positions[i]] = bits[i] - '0';

    for (int p = 1; p <= 8; p *= 2) {
        int parity = 0;

        for (int i = 1; i <= 12; i++) {
            if ((i & p) && i != p)
                parity ^= code[i];
        }

        code[p] = parity;
    }

    string hamming = "";

    for (int i = 1; i <= 12; i++)
        hamming += char(code[i] + '0');

    cout << "ASCII bits: " << bits << endl;
    cout << "Generated Hamming code: " << hamming << endl;

    int sent = 0;

    while (sent < 12) {
        int n = send(clientSocket, hamming.c_str() + sent, 12 - sent, 0);
        if (n <= 0) {
            cout << "Sending failed" << endl;
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }
        sent += n;
    }

    cout << "Hamming code sent successfully" << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
