#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const string LINE(56, '=');

void printTitle(const string& title) {
    cout << LINE << '\n' << title << '\n' << LINE << '\n';
}

string trim(const string& text) {
    const string spaces = " \t\r\n";
    size_t begin = text.find_first_not_of(spaces);
    if (begin == string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(spaces);
    return text.substr(begin, end - begin + 1);
}

// Показывает подсказку и читает строку; если ввод закрыт, завершает программу
string readText(const string& prompt) {
    cout << prompt;
    string text;
    if (!getline(cin, text)) {
        exit(0);
    }
    return trim(text);
}

bool isNumber(const string& text) {
    if (text.empty() || text.size() > 9) {
        return false;
    }
    for (char symbol : text) {
        if (symbol < '0' || symbol > '9') {
            return false;
        }
    }
    return true;
}

vector<string> split(const string& text, char separator) {
    vector<string> parts{""};
    for (char symbol : text) {
        if (symbol == separator) {
            parts.push_back("");
        } else {
            parts.back() += symbol;
        }
    }
    return parts;
}

// Делит строку на count целых неотрицательных чисел; false, если не получилось
bool parseParts(const string& text, char separator, size_t count, vector<int>& numbers) {
    vector<string> parts = split(text, separator);
    if (parts.size() != count) {
        return false;
    }
    numbers.clear();
    for (const auto& part : parts) {
        if (!isNumber(part)) {
            return false;
        }
        numbers.push_back(stoi(part));
    }
    return true;
}

// Секунды от начала суток для ЧЧ:ММ:СС (или ЧЧ:ММ)
bool parseTime(const string& text, bool withSeconds, long long& seconds) {
    vector<int> parts;
    if (!parseParts(text, ':', withSeconds ? 3 : 2, parts)) {
        return false;
    }
    int hours = parts[0], minutes = parts[1];
    int rest = withSeconds ? parts[2] : 0;
    if (hours > 23 || minutes > 59 || rest > 59) {
        return false;
    }
    seconds = hours * 3600 + minutes * 60 + rest;
    return true;
}

// Миллисекунды от начала суток для ЧЧ:ММ:СС.ммм
bool parseTimeMs(const string& text, long long& ms) {
    vector<string> parts = split(text, '.');
    if (parts.size() != 2 || parts[1].size() != 3 || !isNumber(parts[1])) {
        return false;
    }
    long long seconds;
    if (!parseTime(parts[0], true, seconds)) {
        return false;
    }
    ms = seconds * 1000 + stoi(parts[1]);
    return true;
}

bool readTime(const string& prompt, bool withSeconds, long long& seconds) {
    string text = readText(prompt);
    if (!parseTime(text, withSeconds, seconds)) {
        cout << "Ошибка! Нужно время в виде " << (withSeconds ? "ЧЧ:ММ:СС" : "ЧЧ:ММ") << '\n';
        return false;
    }
    return true;
}

bool readTimeMs(const string& prompt, long long& ms) {
    string text = readText(prompt);
    if (!parseTimeMs(text, ms)) {
        cout << "Ошибка! Нужно время в виде ЧЧ:ММ:СС.ммм\n";
        return false;
    }
    return true;
}

// Вариант 8
void task08Part1() {
    printTitle("Вариант 8. Задача 1: минуты от начала суток");
    long long value;
    if (!readTime("Время (ЧЧ:ММ): ", false, value)) {
        return;
    }
    cout << "От начала суток прошло " << value / 60 << " мин\n";
}

void task08Part2() {
    printTitle("Вариант 8. Задача 2: победитель гонки");
    long long first, second;
    if (!readTimeMs("Финиш первого автомобиля (ЧЧ:ММ:СС.ммм): ", first) ||
        !readTimeMs("Финиш второго автомобиля (ЧЧ:ММ:СС.ммм): ", second)) {
        return;
    }

    if (first == second) {
        cout << "Автомобили финишировали одновременно\n";
        return;
    }
    cout << "Победил автомобиль " << (first < second ? 1 : 2) << '\n';
    cout << "Разрыв: " << llabs(second - first) << " мс\n";
}

void task08() {
    task08Part1();
    task08Part2();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task08();
    return 0;
}
