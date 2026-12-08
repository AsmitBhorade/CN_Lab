
#include <iostream>
#include <sstream>
#include <string>
#include <cmath>
#include <winsock2.h>
using namespace std;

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

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(5015);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&server, sizeof(server));
    listen(serverSocket, 5);

    cout << "Calculator server waiting..." << endl;

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);
    cout << "Client connected." << endl;

    string request;

    if (receiveLine(clientSocket, request)) {
        string operation;
        double a, b, result = 0;

        stringstream ss(request);
        ss >> operation >> a;

        if (operation == "SIN" || operation == "COS" ||
            operation == "TAN") {

            const double pi = 3.14159265358979323846;
            double radians = a * pi / 180.0;

            if (operation == "SIN")
                result = sin(radians);
            else if (operation == "COS")
                result = cos(radians);
            else if (operation == "TAN") {
                if (fabs(cos(radians)) < 1e-10) {
                    sendAll(clientSocket, "Undefined\n");
                    closesocket(clientSocket);
                    closesocket(serverSocket);
                    WSACleanup();
                    return 0;
                }
                result = tan(radians);
            }
        }
        else {
            ss >> b;

            if (operation == "ADD")
                result = a + b;
            else if (operation == "SUB")
                result = a - b;
            else if (operation == "MUL")
                result = a * b;
            else if (operation == "DIV") {
                if (b == 0) {
                    sendAll(clientSocket, "Division by zero\n");
                    closesocket(clientSocket);
                    closesocket(serverSocket);
                    WSACleanup();
                    return 0;
                }
                result = a / b;
            }
            else {
                sendAll(clientSocket, "Invalid operation\n");
                closesocket(clientSocket);
                closesocket(serverSocket);
                WSACleanup();
                return 0;
            }
        }

        cout << "Request: " << request << endl;

        string response = to_string(result) + "\n";
        sendAll(clientSocket, response);
        cout << "Result sent: " << result << endl;
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
