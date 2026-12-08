
#include <iostream>
#include <string>
#include <winsock2.h>
#include <windows.h>
using namespace std;

struct ThreadData {
    SOCKET socket;
    volatile LONG running;
};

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

DWORD WINAPI receiveMessages(LPVOID parameter) {
    ThreadData* data = (ThreadData*)parameter;
    string message;

    while (InterlockedCompareExchange(&data->running, 1, 1)) {
        if (!receiveLine(data->socket, message)) break;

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

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5018);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 5) == SOCKET_ERROR) {
        cout << "Listen failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Chat server waiting for client..." << endl;

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Client connection failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client connected. Start chatting!" << endl;
    cout << "Type /quit to exit." << endl;

    ThreadData data;
    data.socket = clientSocket;
    data.running = 1;

    HANDLE receiver = CreateThread(NULL, 0, receiveMessages, &data, 0, NULL);

    if (receiver == NULL) {
        cout << "Thread creation failed." << endl;
        closesocket(clientSocket);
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

        if (!sendAll(clientSocket, message + "\n")) {
            InterlockedExchange(&data.running, 0);
            break;
        }

        if (message == "/quit") {
            InterlockedExchange(&data.running, 0);
            break;
        }
    }

    shutdown(clientSocket, SD_BOTH);
    InterlockedExchange(&data.running, 0);

    WaitForSingleObject(receiver, INFINITE);
    CloseHandle(receiver);

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
