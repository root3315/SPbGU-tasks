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
const int NOW_MIN_YEAR = 1900;  // допустимые годы для расчётов от текущего момента
const int NOW_MAX_YEAR = 2100;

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

bool parseDateTime(const string& text, bool withSeconds, int minYear, int maxYear,
                   long long& moment) {
    istringstream stream(text);
    string datePart, timePart, extra;
    if (!(stream >> datePart >> timePart) || (stream >> extra)) {
        return false;
    }
    Date date;
    long long seconds;
    if (!parseDate(datePart, minYear, maxYear, date) ||
        !parseTime(timePart, withSeconds, seconds)) {
        return false;
    }
    moment = toMoment(date, seconds);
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

bool readDateTime(const string& prompt, bool withSeconds, int minYear, int maxYear,
                  long long& moment) {
    string text = readText(prompt);
    if (!parseDateTime(text, withSeconds, minYear, maxYear, moment)) {
        cout << "Ошибка! Нужны дата и время в виде "
             << (withSeconds ? "ДД.ММ.ГГГГ ЧЧ:ММ:СС" : "ДД.ММ.ГГГГ ЧЧ:ММ") << ", год от "
             << minYear << " до " << maxYear << '\n';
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

// ЧЧ:ММ по 12-часовой шкале: 00:30 -> 12:30 am, 12:05 -> 12:05 pm
string format12Hour(long long seconds, const string& am, const string& pm) {
    long long hours = seconds / 3600, minutes = seconds % 3600 / 60;
    return to_string((hours + 11) % 12 + 1) + ':' + padded(minutes, 2) + (hours < 12 ? am : pm);
}

// Вариант 7
void task07Part1() {
    printTitle("Вариант 7. Задача 1: 12-часовой формат с am/pm");
    long long value;
    if (!readTime("Время (ЧЧ:ММ): ", false, value)) {
        return;
    }
    cout << "Результат: " << format12Hour(value, " am", " pm") << '\n';
}

void task07Part2() {
    printTitle("Вариант 7. Задача 2: время до старта корабля");
    long long launch;
    if (!readDateTime("Дата и время старта (ДД.ММ.ГГГГ ЧЧ:ММ:СС): ", true, NOW_MIN_YEAR,
                      NOW_MAX_YEAR, launch)) {
        return;
    }

    long long current = now();
    cout << "Сейчас: " << formatDateTime(current) << '\n';
    if (launch <= current) {
        cout << "Старт уже состоялся\n";
        return;
    }
    int months = fullMonthsBetween(current, launch);
    long long rest = launch - addMonthsToMoment(current, months);
    cout << "До старта осталось:\n";
    cout << "  месяцев: " << months << '\n';
    cout << "  дней:    " << rest / SECONDS_IN_DAY << '\n';
    cout << "  часов:   " << rest % SECONDS_IN_DAY / 3600 << '\n';
    cout << "  минут:   " << rest % 3600 / 60 << '\n';
    cout << "  секунд:  " << rest % 60 << '\n';
}

void task07() {
    task07Part1();
    task07Part2();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task07();
    return 0;
}
