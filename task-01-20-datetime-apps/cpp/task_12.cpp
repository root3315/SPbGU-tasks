#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const string LINE(56, '=');

struct Date {
    int year;
    int month;
    int day;
};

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

bool isLeap(long long year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (month == 2 && isLeap(year)) ? 29 : days[month - 1];
}

// Номер дня от 01.01.1970 (может быть отрицательным)
long long toDays(const Date& date) {
    long long year = date.month <= 2 ? date.year - 1 : date.year;
    long long era = floorDiv(year, 400);
    long long yearOfEra = year - era * 400;
    long long monthIndex = (date.month + 9) % 12;  // март = 0
    long long dayOfYear = (153 * monthIndex + 2) / 5 + date.day - 1;
    long long dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
    return era * 146097 + dayOfEra - 719468;
}

// Сколько дней прошло от 1 января до даты: у 1 января — 0
long long dayOfYear(const Date& date) {
    return toDays(date) - toDays({date.year, 1, 1});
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

// Дата из чисел; false, если такой даты нет
bool makeDate(int year, int month, int day, int minYear, int maxYear, Date& date) {
    if (year < minYear || year > maxYear || month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return false;
    }
    date = {year, month, day};
    return true;
}

bool parseDate(const string& text, int minYear, int maxYear, Date& date) {
    vector<int> parts;
    if (!parseParts(text, '.', 3, parts)) {
        return false;
    }
    return makeDate(parts[2], parts[1], parts[0], minYear, maxYear, date);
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

bool readDate(const string& prompt, Date& date, int minYear = 1, int maxYear = 9999) {
    string text = readText(prompt);
    if (!parseDate(text, minYear, maxYear, date)) {
        cout << "Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от " << minYear << " до " << maxYear
             << '\n';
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

// Вариант 12
void task12Part1() {
    printTitle("Вариант 12. Задача 1: миллисекунды между значениями времени");
    long long first, second;
    if (!readTimeMs("Первое время (ЧЧ:ММ:СС.ммм): ", first) ||
        !readTimeMs("Второе время (ЧЧ:ММ:СС.ммм): ", second)) {
        return;
    }
    cout << "Между значениями " << llabs(second - first) << " мс\n";
}

void task12Part2() {
    printTitle("Вариант 12. Задача 2: парламентские каникулы");
    Date value;
    if (!readDate("Дата начала каникул (ДД.ММ.ГГГГ): ", value)) {
        return;
    }

    long long passed = dayOfYear(value);
    long long left = toDays({value.year, 12, 31}) - toDays(value);
    cout << "Полных недель от начала года: " << passed / 7 << '\n';
    cout << "Дней до конца года: " << left << '\n';
}

void task12() {
    task12Part1();
    task12Part2();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task12();
    return 0;
}
