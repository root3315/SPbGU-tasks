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

// Переводит строку в число строковым потоком; лишние символы после числа — ошибка
template <typename T>
bool parseNumber(const string& text, T& value) {
    istringstream iss(text);
    char extra;
    return (iss >> value) && !(iss >> extra);
}

// Делит строку на токены по разделителю с помощью stringstream
vector<string> splitTokens(const string& line, char delimiter) {
    vector<string> tokens;
    stringstream ss(line);
    string token;
    while (getline(ss, token, delimiter)) {
        tokens.push_back(trim(token));
    }
    return tokens;
}

// Принимает строку "Имя;Возраст;Город" и выводит поля по отдельности
void printPersonRecord(const string& line) {
    vector<string> tokens = splitTokens(line, ';');
    if (tokens.size() != 3) {
        cout << "Ошибка: нужно 3 поля, найдено " << tokens.size() << "\n";
        return;
    }
    int age;
    if (!parseNumber(tokens[1], age) || age < 0 || age > 150) {
        cout << "Ошибка: возраст \"" << tokens[1] << "\" не число от 0 до 150\n";
        return;
    }
    cout << "  Имя:     " << tokens[0] << "\n";
    cout << "  Возраст: " << age << "\n";
    cout << "  Город:   " << tokens[2] << "\n";
}

void task18() {
    cout << "Строки вида Имя;Возраст;Город, пустая строка — конец\n";
    string line;
    while (readLine("> ", line) && !trim(line).empty()) {
        printPersonRecord(line);
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task18();
    return 0;
}
