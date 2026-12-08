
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
        if (data.size() > 20)
            return false;
    }
}

int main(int argc, char* argv[]) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(5010);

    const char* ip = "127.0.0.1";

    if (argc > 1)
        ip = argv[1];

    server.sin_addr.s_addr = inet_addr(ip);

    if (connect(clientSocket, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Connection failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string data, generator;

    cout << "Enter data bits: ";
    cin >> data;

    cout << "Enter generator bits: ";
    cin >> generator;

    if (data.empty() || data.size() > 500 ||
        data.find_first_not_of("01") != string::npos ||
        generator.size() < 2 || generator.size() > 20 ||
        generator[0] != '1' || generator.back() != '1' ||
        generator.find_first_not_of("01") != string::npos) {
        cout << "Invalid data or generator\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string padded = data + string(generator.size() - 1, '0');
    string remainder = divideCRC(padded, generator);
    string frame = data + remainder;

    cout << "CRC remainder: " << remainder << endl;
    cout << "Transmitted frame: " << frame << endl;

    if (!sendLine(clientSocket, generator + "|" + frame)) {
        cout << "Sending failed\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string response;

    if (!receiveLine(clientSocket, response)) {
        cout << "Server response failed\n";
    } else if (response == "N") {
        cout << "Error detected by receiver. Retransmitting...\n";

        if (sendLine(clientSocket, frame) && receiveLine(clientSocket, response)) {
            if (response == "A")
                cout << "Retransmission successful\n";
            else
                cout << "Transmission failed\n";
        } else {
            cout << "Retransmission failed\n";
        }
    } else if (response == "A") {
        cout << "Receiver accepted the frame. No error detected\n";
    } else {
        cout << "Transmission failed\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
