
#include <iostream>
#include <string>
using namespace std;

int main() {
    string bits;

    cout << "Enter binary data: ";
    cin >> bits;

    for (char b : bits) {
        if (b != '0' && b != '1') {
            cout << "Invalid binary input";
            return 0;
        }
    }

    cout << "\nUnipolar NRZ: ";
    for (char b : bits) {
        if (b == '1')
            cout << "+ ";
        else
            cout << "0 ";
    }

    cout << "\nPolar NRZ: ";
    for (char b : bits) {
        if (b == '1')
            cout << "+ ";
        else
            cout << "- ";
    }

    cout << "\nNRZ Inverted: ";
    char level = '-';
    for (char b : bits) {
        if (b == '1') {
            if (level == '+')
                level = '-';
            else
                level = '+';
        }
        cout << level << " ";
    }

    cout << "\nBipolar AMI: ";
    level = '-';
    for (char b : bits) {
        if (b == '1') {
            if (level == '+')
                level = '-';
            else
                level = '+';
            cout << level << " ";
        } else {
            cout << "0 ";
        }
    }

    cout << "\nManchester: ";
    for (char b : bits) {
        if (b == '0')
            cout << "+- ";
        else
            cout << "-+ ";
    }

    cout << "\nDifferential Manchester: ";
    level = '+';
    for (char b : bits) {
        if (b == '0') {
            if (level == '+')
                level = '-';
            else
                level = '+';
        }

        cout << level;

        if (level == '+')
            level = '-';
        else
            level = '+';

        cout << level << " ";
    }

    cout << endl;
    return 0;
}
