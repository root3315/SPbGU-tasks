#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

// Читает строку целиком; false, если ввод закрыт
bool readLine(const string& prompt, string& line) {
    cout << prompt;
    if (!getline(cin, line)) {
        cout << '\n';
        return false;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t");
    if (first == string::npos) {
        return "";
    }
    size_t last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

// Число символов в строке UTF-8: байты продолжения (10xxxxxx) не считаются
size_t utf8Length(const string& text) {
    size_t count = 0;
    for (unsigned char ch : text) {
        if ((ch & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

// setw считает байты, а русская буква в UTF-8 занимает два байта.
// Поправка на лишние байты выравнивает столбцы по символам.
int cellWidth(const string& text, int width) {
    return width + static_cast<int>(text.size() - utf8Length(text));
}

// Октет: от 1 до 3 цифр, без ведущих нулей, не больше 255
bool checkOctet(const string& octet, string& reason) {
    if (octet.empty() || octet.size() > 3) {
        reason = "часть \"" + octet + "\" должна содержать от 1 до 3 цифр";
        return false;
    }
    for (char ch : octet) {
        if (!isdigit(static_cast<unsigned char>(ch))) {
            reason = "часть \"" + octet + "\" содержит не цифру";
            return false;
        }
    }
    if (octet.size() > 1 && octet[0] == '0') {
        reason = "часть \"" + octet + "\" начинается с нуля";
        return false;
    }
    if (stoi(octet) > 255) {
        reason = "часть " + octet + " больше 255";
        return false;
    }
    return true;
}

bool checkIp(const string& ip, string& reason) {
    // Ровно три точки: так отсекаются и "1.2.3", и "1.2.3.4."
    if (count(ip.begin(), ip.end(), '.') != 3) {
        reason = "нужно 4 числа через точку";
        return false;
    }
    stringstream ss(ip);
    string octet;
    while (getline(ss, octet, '.')) {
        if (!checkOctet(octet, reason)) {
            return false;
        }
    }
    return true;
}

void printIpCheck(const string& ip) {
    string reason;
    cout << left << setw(cellWidth(ip, 18)) << ip;
    if (checkIp(ip, reason)) {
        cout << "корректный\n";
    } else {
        cout << "ошибка: " << reason << "\n";
    }
}

void task20() {
    cout << "Примеры:\n";
    const vector<string> examples{"192.168.1.1", "0.0.0.0", "255.255.255.255", "256.1.1.1",
                                  "192.168.1", "192.168.01.1", "10.0.0.a", "1.2.3.4."};
    for (const string& ip : examples) {
        printIpCheck(ip);
    }

    cout << "\nСвои адреса, пустая строка — конец\n";
    string line;
    while (readLine("> ", line) && !trim(line).empty()) {
        printIpCheck(trim(line));
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task20();
    return 0;
}
