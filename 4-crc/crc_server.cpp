
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

string divideCRC(string bits, string generator) {
    for (int i = 0; i <= (int)bits.size() - (int)generator.size(); i++) {
        if (bits[i] == '1') {
            for (int j = 0; j < (int)generator.size(); j++)
                bits[i + j] = (bits[i + j] == generator[j]) ? '0' : '1';
        }
    }
    return bits.substr(bits.size() - generator.size() + 1);
}

bool receiveLine(SOCKET s, string &data) {
    data = "";
    char ch;

    while (true) {
        int n = recv(s, &ch, 1, 0);
        if (n <= 0)
            return false;
        if (ch == '\n')
            return true;

        data += ch;
        if (data.size() > 2048)
            return false;
    }
}

bool sendLine(SOCKET s, string data) {
    data += "\n";
    int sent = 0;

    while (sent < (int)data.size()) {
        int n = send(s, data.c_str() + sent, (int)data.size() - sent, 0);
        if (n <= 0)
            return false;
        sent += n;
    }
    return true;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5010);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR ||
        listen(serverSocket, 1) == SOCKET_ERROR) {
        cout << "Server setup failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server waiting for client...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string message;

    if (!receiveLine(clientSocket, message)) {
        cout << "Receiving failed\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int separator = message.find('|');

    if (separator == (int)string::npos) {
        cout << "Invalid data received\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string generator = message.substr(0, separator);
    string frame = message.substr(separator + 1);

    if (generator.size() < 2 || generator.size() > 20 ||
        generator[0] != '1' || generator.back() != '1' ||
        generator.find_first_not_of("01") != string::npos ||
        frame.size() < generator.size() ||
        frame.find_first_not_of("01") != string::npos) {
        cout << "Invalid generator or frame\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Received generator: " << generator << endl;
    cout << "Received frame: " << frame << endl;

    int position;
    cout << "Enter error position to simulate (0 for no error): ";
    cin >> position;

    if (position >= 1 && position <= (int)frame.size())
        frame[position - 1] = (frame[position - 1] == '0') ? '1' : '0';

    cout << "Frame checked: " << frame << endl;

    string remainder = divideCRC(frame, generator);
    cout << "CRC remainder: " << remainder << endl;

    if (remainder.find('1') != string::npos) {
        cout << "Error detected. Requesting retransmission...\n";

        if (!sendLine(clientSocket, "N") ||
            !receiveLine(clientSocket, frame)) {
            cout << "Retransmission failed\n";
        } else {
            cout << "Retransmitted frame: " << frame << endl;
            remainder = divideCRC(frame, generator);
            cout << "New CRC remainder: " << remainder << endl;

            if (remainder.find('1') == string::npos) {
                cout << "No error detected after retransmission\n";
                sendLine(clientSocket, "A");
            } else {
                cout << "Error still detected\n";
                sendLine(clientSocket, "F");
            }
        }
    } else {
        cout << "No error detected\n";
        sendLine(clientSocket, "A");
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
