
#include <iostream>
#include <string>
#include <winsock2.h>
#include <windows.h>
using namespace std;

struct ThreadData {
    SOCKET socket;
    sockaddr_in client;
    volatile LONG running;
};

DWORD WINAPI receiveMessages(LPVOID parameter) {
    ThreadData* data = (ThreadData*)parameter;
    char buffer[1500];

    while (InterlockedCompareExchange(&data->running, 1, 1)) {
        sockaddr_in sender;
        int senderLen = sizeof(sender);

        int n = recvfrom(data->socket, buffer, sizeof(buffer) - 1, 0,
                         (sockaddr*)&sender, &senderLen);

        if (n == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAETIMEDOUT)
                continue;
            break;
        }

        if (sender.sin_addr.s_addr != data->client.sin_addr.s_addr ||
            sender.sin_port != data->client.sin_port)
            continue;

        buffer[n] = '\0';
        string message(buffer);

        if (message == "/quit") {
            cout << "\nClient left the chat." << endl;
            InterlockedExchange(&data->running, 0);
            break;
        }

        cout << "\nClient: " << message << endl;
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

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5019);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "UDP chat server waiting for client..." << endl;

    char buffer[1500];
    sockaddr_in client{};
    int clientLen = sizeof(client);

    int n = recvfrom(serverSocket, buffer, sizeof(buffer) - 1, 0,
                     (sockaddr*)&client, &clientLen);

    if (n == SOCKET_ERROR) {
        cout << "Client registration failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    buffer[n] = '\0';

    if (string(buffer) != "JOIN") {
        cout << "Invalid client request." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string reply = "JOINED";
    sendto(serverSocket, reply.c_str(), (int)reply.size(), 0,
           (sockaddr*)&client, clientLen);

    DWORD timeout = 500;
    setsockopt(serverSocket, SOL_SOCKET, SO_RCVTIMEO,
           (const char*)&timeout, sizeof(timeout));

    cout << "Client connected. Start chatting!" << endl;
    cout << "Type /quit to exit." << endl;

    ThreadData data;
    data.socket = serverSocket;
    data.client = client;
    data.running = 1;

    HANDLE receiver = CreateThread(NULL, 0, receiveMessages, &data, 0, NULL);

    if (receiver == NULL) {
        cout << "Thread creation failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    while (InterlockedCompareExchange(&data.running, 1, 1)) {
        string message;
        cout << "You: ";

        if (!getline(cin, message)) break;

        if (!InterlockedCompareExchange(&data.running, 1, 1))
            break;

        int sent = sendto(serverSocket, message.c_str(),
                          (int)message.size(), 0,
                          (sockaddr*)&client, sizeof(client));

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

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
