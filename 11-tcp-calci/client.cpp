
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
using namespace std;

bool sendAll(SOCKET s, const string& message) {
    int total = 0;

    while (total < (int)message.size()) {
        int n = send(s, message.c_str() + total,
                     (int)message.size() - total, 0);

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

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5015);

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

    cout << "Connected to calculator server." << endl;
    cout << "\n1. Addition" << endl;
    cout << "2. Subtraction" << endl;
    cout << "3. Multiplication" << endl;
    cout << "4. Division" << endl;
    cout << "5. Sine" << endl;
    cout << "6. Cosine" << endl;
    cout << "7. Tangent" << endl;

    int choice;
    cout << "Enter choice: ";
    cin >> choice;

    string operation;
    double a, b;
    string request;

    if (choice >= 1 && choice <= 4) {
        cout << "Enter two numbers: ";
        cin >> a >> b;

        if (choice == 1) operation = "ADD";
        if (choice == 2) operation = "SUB";
        if (choice == 3) operation = "MUL";
        if (choice == 4) operation = "DIV";

        request = operation + " " + to_string(a) +
                  " " + to_string(b) + "\n";
    }
    else if (choice >= 5 && choice <= 7) {
        cout << "Enter angle in degrees: ";
        cin >> a;

        if (choice == 5) operation = "SIN";
        if (choice == 6) operation = "COS";
        if (choice == 7) operation = "TAN";

        request = operation + " " + to_string(a) + "\n";
    }
    else {
        cout << "Invalid choice." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    sendAll(clientSocket, request);

    string response;

    if (receiveLine(clientSocket, response))
        cout << "Result from server: " << response << endl;
    else
        cout << "No response from server." << endl;

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
