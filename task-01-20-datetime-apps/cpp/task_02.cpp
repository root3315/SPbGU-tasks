#include <chrono>
#include <cstdlib>
#include <ctime>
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
const vector<string> WEEKDAYS{"Понедельник", "Вторник", "Среда",      "Четверг",
                              "Пятница",     "Суббота", "Воскресенье"};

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

long long floorMod(long long value, long long divisor) {
    return value - floorDiv(value, divisor) * divisor;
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

Date fromDays(long long days) {
    days += 719468;
    long long era = floorDiv(days, 146097);
    long long dayOfEra = days - era * 146097;
    long long yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
    long long dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
    long long monthIndex = (5 * dayOfYear + 2) / 153;
    int day = static_cast<int>(dayOfYear - (153 * monthIndex + 2) / 5 + 1);
    int month = static_cast<int>(monthIndex < 10 ? monthIndex + 3 : monthIndex - 9);
    int year = static_cast<int>(yearOfEra + era * 400 + (month <= 2 ? 1 : 0));
    return {year, month, day};
}

// Момент времени: секунды от 01.01.1970 00:00:00 по местному времени
long long toMoment(const Date& date, long long secondsOfDay) {
    return toDays(date) * SECONDS_IN_DAY + secondsOfDay;
}

Date momentDate(long long moment) {
    return fromDays(floorDiv(moment, SECONDS_IN_DAY));
}

long long now() {
    time_t current = time(nullptr);
    tm local = *localtime(&current);
    Date today{local.tm_year + 1900, local.tm_mon + 1, local.tm_mday};
    return toMoment(today, local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec);
}

Date today() {
    return momentDate(now());
}

// Номер дня недели: 1 — понедельник, 7 — воскресенье
int weekday(const Date& date) {
    return static_cast<int>(floorMod(toDays(date) + 3, 7)) + 1;  // 01.01.1970 — четверг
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

bool readInt(const string& prompt, int low, int high, int& value) {
    string text = readText(prompt);
    if (!isNumber(text) || stoi(text) < low || stoi(text) > high) {
        cout << "Ошибка! Нужно целое число от " << low << " до " << high << '\n';
        return false;
    }
    value = stoi(text);
    return true;
}

string padded(long long value, int width) {
    ostringstream out;
    out << setfill('0') << setw(width) << value;
    return out.str();
}

string formatDate(const Date& date) {
    return padded(date.day, 2) + '.' + padded(date.month, 2) + '.' + padded(date.year, 4);
}

string formatTime(long long seconds) {
    return padded(seconds / 3600, 2) + ':' + padded(seconds % 3600 / 60, 2) + ':' +
           padded(seconds % 60, 2);
}

string formatTimeMs(long long ms) {
    return formatTime(ms / 1000) + '.' + padded(ms % 1000, 3);
}

// Дата и время системных часов с миллисекундами
string formatClockMs(chrono::system_clock::time_point point) {
    time_t seconds = chrono::system_clock::to_time_t(point);
    tm local = *localtime(&seconds);
    long long ms = chrono::duration_cast<chrono::milliseconds>(point.time_since_epoch()).count();
    Date date{local.tm_year + 1900, local.tm_mon + 1, local.tm_mday};
    long long secondsOfDay = local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec;
    return formatDate(date) + ' ' + formatTimeMs(secondsOfDay * 1000 + ms % 1000);
}

// Вариант 2
void task02Part1() {
    printTitle("Вариант 2. Задача 1: дата из года, месяца и дня");
    int year, month, day;
    if (!readInt("Год: ", 1, 9999, year) || !readInt("Месяц: ", 1, 12, month) ||
        !readInt("День: ", 1, 31, day)) {
        return;
    }

    Date value;
    if (!makeDate(year, month, day, 1, 9999, value)) {
        cout << "Ошибка! В месяце " << month << " года " << year << " только "
             << daysInMonth(year, month) << " дн.\n";
        return;
    }
    cout << "Дата: " << formatDate(value) << ", " << WEEKDAYS[weekday(value) - 1] << '\n';
}

void task02Part2() {
    printTitle("Вариант 2. Задача 2: время работы программы");
    auto start = chrono::system_clock::now();
    readText("Программа работает. Нажмите Enter, чтобы закрыть её...");
    auto end = chrono::system_clock::now();

    cout << "Начало работы:    " << formatClockMs(start) << '\n';
    cout << "Окончание работы: " << formatClockMs(end) << '\n';
    cout << "Длительность работы: "
         << chrono::duration_cast<chrono::milliseconds>(end - start).count() << " мс\n";
}

void task02() {
    task02Part1();
    task02Part2();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task02();
    return 0;
}
