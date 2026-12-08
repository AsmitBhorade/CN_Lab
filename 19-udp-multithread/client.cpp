
#include <iostream>
#include <string>
#include <winsock2.h>
#include <windows.h>
using namespace std;

struct ThreadData {
    SOCKET socket;
    volatile LONG running;
};

DWORD WINAPI receiveMessages(LPVOID parameter) {
    ThreadData* data = (ThreadData*)parameter;
    char buffer[1500];

    while (InterlockedCompareExchange(&data->running, 1, 1)) {
        int n = recvfrom(data->socket, buffer, sizeof(buffer) - 1,
                         0, NULL, NULL);

        if (n == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAETIMEDOUT)
                continue;
            break;
        }

        buffer[n] = '\0';
        string message(buffer);

        if (message == "/quit") {
            cout << "\nServer left the chat." << endl;
            InterlockedExchange(&data->running, 0);
            break;
        }

        cout << "\nServer: " << message << endl;
        cout << "You: " << flush;
    }

    InterlockedExchange(&data->running, 0);
    return 0;
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed." << endl;
        return 1;
    }

    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5019);

    string ip;
    cout << "Enter server IP address: ";
    cin >> ip;
    cin.ignore();

    server.sin_addr.s_addr = inet_addr(ip.c_str());

    if (server.sin_addr.s_addr == INADDR_NONE) {
        cout << "Invalid IP address." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    DWORD timeout = 5000;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    string joinMessage = "JOIN";

    sendto(clientSocket, joinMessage.c_str(), (int)joinMessage.size(),
           0, (sockaddr*)&server, sizeof(server));

    char response[100];
    int n = recvfrom(clientSocket, response, sizeof(response) - 1,
                     0, NULL, NULL);

    if (n == SOCKET_ERROR) {
        cout << "Server did not respond." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    response[n] = '\0';

    if (string(response) != "JOINED") {
        cout << "Server registration failed." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    timeout = 500;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
           (const char*)&timeout, sizeof(timeout));

    cout << "Connected to UDP chat server. Start chatting!" << endl;
    cout << "Type /quit to exit." << endl;

    ThreadData data;
    data.socket = clientSocket;
    data.running = 1;

    HANDLE receiver = CreateThread(NULL, 0, receiveMessages, &data, 0, NULL);

    if (receiver == NULL) {
        cout << "Thread creation failed." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    while (InterlockedCompareExchange(&data.running, 1, 1)) {
        string message;
        cout << "You: ";

        if (!getline(cin, message)) break;

        if (!InterlockedCompareExchange(&data.running, 1, 1))
            break;

        int sent = sendto(clientSocket, message.c_str(),
                          (int)message.size(), 0,
                          (sockaddr*)&server, sizeof(server));

        if (sent == SOCKET_ERROR) {
            InterlockedExchange(&data.running, 0);
            break;
        }

        if (message == "/quit") {
            InterlockedExchange(&data.running, 0);
            break;
        }
    }

    InterlockedExchange(&data.running, 0);

    WaitForSingleObject(receiver, INFINITE);
    CloseHandle(receiver);

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
