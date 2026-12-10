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

long long momentSeconds(long long moment) {
    return floorMod(moment, SECONDS_IN_DAY);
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

// Сколько дней прошло от 1 января до даты: у 1 января — 0
long long dayOfYear(const Date& date) {
    return toDays(date) - toDays({date.year, 1, 1});
}

// Сдвиг на months месяцев; 31-е число в коротком месяце становится последним днём
Date addMonths(const Date& date, int months) {
    long long index = date.year * 12LL + date.month - 1 + months;
    int year = static_cast<int>(floorDiv(index, 12));
    int month = static_cast<int>(floorMod(index, 12)) + 1;
    int day = date.day;
    if (day > daysInMonth(year, month)) {
        day = daysInMonth(year, month);
    }
    return {year, month, day};
}

long long addMonthsToMoment(long long moment, int months) {
    return toMoment(addMonths(momentDate(moment), months), momentSeconds(moment));
}

// Число полных месяцев от start до end (start не позже end)
int fullMonthsBetween(long long start, long long end) {
    Date first = momentDate(start), last = momentDate(end);
    int months = (last.year - first.year) * 12 + last.month - first.month;
    if (addMonthsToMoment(start, months) > end) {
        --months;
    }
    return months;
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

bool readInt(const string& prompt, int low, int high, int& value) {
    string text = readText(prompt);
    if (!isNumber(text) || stoi(text) < low || stoi(text) > high) {
        cout << "Ошибка! Нужно целое число от " << low << " до " << high << '\n';
        return false;
    }
    value = stoi(text);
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

string formatDateTime(long long moment) {
    return formatDate(momentDate(moment)) + ' ' + formatTime(momentSeconds(moment));
}

// Вариант 1
void task01Part1() {
    printTitle("Вариант 1. Задача 1: месяцы между двумя датами");
    Date first, second;
    if (!readDate("Первая дата (ДД.ММ.ГГГГ): ", first) ||
        !readDate("Вторая дата (ДД.ММ.ГГГГ): ", second)) {
        return;
    }

    long long start = toMoment(first, 0), end = toMoment(second, 0);
    if (end < start) {
        swap(start, end);
    }
    cout << "Полных месяцев между " << formatDate(momentDate(start)) << " и "
         << formatDate(momentDate(end)) << ": " << fullMonthsBetween(start, end) << '\n';
}

void task01Part2() {
    printTitle("Вариант 1. Задача 2: таймер стиральной машины");
    int duration;
    if (!readInt("Длительность стирки, мин: ", 1, 600, duration)) {
        return;
    }

    long long start = now();
    cout << "Пуск: " << formatDateTime(start) << '\n';
    cout << "Окончание стирки: " << formatDateTime(start + duration * 60LL) << '\n';
}

void task01() {
    task01Part1();
    task01Part2();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task01();
    return 0;
}
