#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const string LINE(56, '=');
const long long SECONDS_IN_DAY = 24 * 60 * 60;

void printTitle(const string& title) {
    cout << LINE << '\n' << title << '\n' << LINE << '\n';
}

// Деление с округлением вниз: нужно для дат до 1970 года
long long floorDiv(long long value, long long divisor) {
    long long result = value / divisor;
    if (value % divisor != 0 && (value < 0) != (divisor < 0)) {
        --result;
    }
    return result;
}

long long floorMod(long long value, long long divisor) {
    return value - floorDiv(value, divisor) * divisor;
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

bool readTime(const string& prompt, bool withSeconds, long long& seconds) {
    string text = readText(prompt);
    if (!parseTime(text, withSeconds, seconds)) {
        cout << "Ошибка! Нужно время в виде " << (withSeconds ? "ЧЧ:ММ:СС" : "ЧЧ:ММ") << '\n';
        return false;
    }
    return true;
}

string padded(long long value, int width) {
    ostringstream out;
    out << setfill('0') << setw(width) << value;
    return out.str();
}

string formatHm(long long seconds) {
    return padded(seconds / 3600, 2) + ':' + padded(seconds % 3600 / 60, 2);
}

void compareTimes(int variant) {
    printTitle("Вариант " + to_string(variant) + ". Задача 1: более раннее время суток");
    long long first, second;
    if (!readTime("Первое время (ЧЧ:ММ): ", false, first) ||
        !readTime("Второе время (ЧЧ:ММ): ", false, second)) {
        return;
    }

    if (first < second) {
        cout << "Раньше первое время: " << formatHm(first) << '\n';
    } else if (second < first) {
        cout << "Раньше второе время: " << formatHm(second) << '\n';
    } else {
        cout << "Значения совпадают: " << formatHm(first) << '\n';
    }
}

// Вариант 16
void task16Part2() {
    printTitle("Вариант 16. Задача 2: продолжительность смены");
    long long start, end;
    if (!readTime("Начало смены (ЧЧ:ММ): ", false, start) ||
        !readTime("Окончание смены (ЧЧ:ММ): ", false, end)) {
        return;
    }

    // смена может перейти через полночь; совпадение времени — смена на сутки
    long long seconds = floorMod(end - start, SECONDS_IN_DAY);
    long long minutes = (seconds == 0 ? SECONDS_IN_DAY : seconds) / 60;
    cout << "Продолжительность смены: " << minutes / 60 << " ч " << minutes % 60 << " мин\n";
}

void task16() {
    compareTimes(16);
    task16Part2();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task16();
    return 0;
}
