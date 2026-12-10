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
const int NOW_MIN_YEAR = 1900;  // допустимые годы для расчётов от текущего момента
const int NOW_MAX_YEAR = 2100;
const vector<string> MONTHS{"Январь", "Февраль", "Март",     "Апрель",  "Май",    "Июнь",
                            "Июль",   "Август",  "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"};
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

// Номер дня недели: 1 — понедельник, 7 — воскресенье
int weekday(const Date& date) {
    return static_cast<int>(floorMod(toDays(date) + 3, 7)) + 1;  // 01.01.1970 — четверг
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

string formatHm(long long seconds) {
    return padded(seconds / 3600, 2) + ':' + padded(seconds % 3600 / 60, 2);
}

string formatTimeMs(long long ms) {
    return formatTime(ms / 1000) + '.' + padded(ms % 1000, 3);
}

string formatDateTime(long long moment) {
    return formatDate(momentDate(moment)) + ' ' + formatTime(momentSeconds(moment));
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

// ЧЧ:ММ по 12-часовой шкале: 00:30 -> 12:30 am, 12:05 -> 12:05 pm
string format12Hour(long long seconds, const string& am, const string& pm) {
    long long hours = seconds / 3600, minutes = seconds % 3600 / 60;
    return to_string((hours + 11) % 12 + 1) + ':' + padded(minutes, 2) + (hours < 12 ? am : pm);
}

string fixed2(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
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

void nextInspection(int variant) {
    printTitle("Вариант " + to_string(variant) + ". Задача 2: следующий осмотр лифта");
    Date last;
    int period;
    if (!readDate("Дата последней профилактики (ДД.ММ.ГГГГ): ", last, NOW_MIN_YEAR,
                  NOW_MAX_YEAR) ||
        !readInt("Периодичность, мес.: ", 1, 120, period)) {
        return;
    }

    Date following = addMonths(last, period);
    cout << "Следующий осмотр: " << formatDate(following) << ", "
         << WEEKDAYS[weekday(following) - 1] << '\n';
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

// Вариант 3
void task03Part1() {
    printTitle("Вариант 3. Задача 1: дата с названием месяца");
    Date value;
    if (!readDate("Дата (ДД.ММ.ГГГГ): ", value)) {
        return;
    }
    cout << "Результат: " << padded(value.day, 2) << ' ' << MONTHS[value.month - 1] << ' '
         << padded(value.year % 100, 2) << '\n';
}

void task03Part2() {
    printTitle("Вариант 3. Задача 2: отчётный квартал");
    Date value;
    if (!readDate("Дата (ДД.ММ.ГГГГ): ", value)) {
        return;
    }
    cout << "Квартал: " << (value.month - 1) / 3 + 1 << '\n';
    cout << "Прошло дней от начала года: " << dayOfYear(value) << '\n';
}

void task03() {
    task03Part1();
    task03Part2();
}

// Вариант 4
void task04Part1() {
    printTitle("Вариант 4. Задача 1: дни между двумя датами");
    Date first, second;
    if (!readDate("Первая дата (ДД.ММ.ГГГГ): ", first) ||
        !readDate("Вторая дата (ДД.ММ.ГГГГ): ", second)) {
        return;
    }
    cout << "Дней между датами: " << llabs(toDays(second) - toDays(first)) << '\n';
}

void task04Part2() {
    printTitle("Вариант 4. Задача 2: трамвай на маршруте");
    long long departure, arrival;
    if (!readTime("Выход на маршрут (ЧЧ:ММ): ", false, departure) ||
        !readTime("Возврат в депо (ЧЧ:ММ): ", false, arrival)) {
        return;
    }

    // трамвай мог вернуться после полуночи
    long long minutes = floorMod(arrival - departure, SECONDS_IN_DAY) / 60;
    cout << "Время на маршруте: " << minutes << " мин\n";
    cout << "Целых часов: " << minutes / 60 << '\n';
}

void task04() {
    task04Part1();
    task04Part2();
}

// Вариант 5
void task05Part1() {
    printTitle("Вариант 5. Задача 1: день, день недели, месяц, год");
    Date value;
    if (!readDate("Дата (ДД.ММ.ГГГГ): ", value)) {
        return;
    }
    cout << "Результат: " << value.day << ' ' << WEEKDAYS[weekday(value) - 1] << ' '
         << MONTHS[value.month - 1] << ' ' << padded(value.year, 4) << '\n';
}

void task05Part2() {
    printTitle("Вариант 5. Задача 2: бег на 3000 м");
    long long start, finish;
    if (!readTime("Время старта (ЧЧ:ММ:СС): ", true, start) ||
        !readTime("Время финиша (ЧЧ:ММ:СС): ", true, finish)) {
        return;
    }

    // забег мог пройти через полночь
    long long seconds = floorMod(finish - start, SECONDS_IN_DAY);
    if (seconds == 0) {
        cout << "Ошибка! Время финиша совпадает со стартом\n";
        return;
    }
    cout << "Дистанция пройдена за " << seconds << " с\n";
    cout << "Средняя скорость: " << fixed2(3000.0 / seconds) << " м/с\n";
}

void task05() {
    task05Part1();
    task05Part2();
}

// Вариант 6
void task06Part1() {
    printTitle("Вариант 6. Задача 1: часы между двумя значениями времени");
    long long first, second;
    if (!readTime("Первое время (ЧЧ:ММ): ", false, first) ||
        !readTime("Второе время (ЧЧ:ММ): ", false, second)) {
        return;
    }

    long long minutes = llabs(second - first) / 60;
    cout << "Между значениями " << minutes / 60 << " ч " << minutes % 60 << " мин\n";
    cout << "В часах: " << fixed2(minutes / 60.0) << '\n';
}

void task06Part2() {
    printTitle("Вариант 6. Задача 2: название месяца в дате");
    Date value;
    if (!readDate("Дата (ДД.ММ.ГГГГ): ", value)) {
        return;
    }
    cout << "Дата: " << value.day << ' ' << MONTHS[value.month - 1] << ' ' << value.year << '\n';
    cout << "Дней в месяце " << MONTHS[value.month - 1] << ": "
         << daysInMonth(value.year, value.month) << '\n';
}

void task06() {
    task06Part1();
    task06Part2();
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

// Вариант 9
void task09Part1() {
    printTitle("Вариант 9. Задача 1: составляющие времени");
    long long value;
    if (!readTimeMs("Время (ЧЧ:ММ:СС.ммм): ", value)) {
        return;
    }
    cout << "Часы: " << value / 3600000 << '\n';
    cout << "Минуты: " << value % 3600000 / 60000 << '\n';
    cout << "Секунды: " << value % 60000 / 1000 << '\n';
    cout << "Миллисекунды: " << value % 1000 << '\n';
}

void task09Part2() {
    printTitle("Вариант 9. Задача 2: будильник");
    long long alarm;
    if (!readTime("Время сигнала (ЧЧ:ММ): ", false, alarm)) {
        return;
    }

    long long current = momentSeconds(now());
    long long left = floorMod(alarm - current, SECONDS_IN_DAY);
    if (left == 0) {
        left = SECONDS_IN_DAY;
    }
    cout << "Сейчас: " << formatTime(current) << '\n';
    // неполная минута считается целой
    cout << "До сигнала осталось " << (left + 59) / 60 << " мин\n";
    cout << "Сигнал начнётся на " << alarm / 60 + 1 << "-й минуте от начала суток\n";
}

void task09() {
    task09Part1();
    task09Part2();
}

// Вариант 10
void task10Part1() {
    printTitle("Вариант 10. Задача 1: 12-часовой формат с a/p");
    long long value;
    if (!readTime("Время (ЧЧ:ММ): ", false, value)) {
        return;
    }
    cout << "Результат: " << format12Hour(value, "a", "p") << '\n';
}

void task10Part2() {
    printTitle("Вариант 10. Задача 2: микроволновая печь");
    int minutes;
    if (!readInt("Время разогрева, мин: ", 1, 99, minutes)) {
        return;
    }

    long long start = now();
    cout << "Старт: " << formatDateTime(start) << '\n';
    cout << "Разогрев завершится: " << formatDateTime(start + minutes * 60LL) << '\n';
}

void task10() {
    task10Part1();
    task10Part2();
}

// Вариант 11
void task11Part1() {
    printTitle("Вариант 11. Задача 1: дни от начала года");
    Date value;
    if (!readDate("Дата (ДД.ММ.ГГГГ): ", value)) {
        return;
    }
    cout << "От начала " << value.year << " года до " << formatDate(value) << " прошло "
         << dayOfYear(value) << " дн.\n";
}

void task11Part2() {
    printTitle("Вариант 11. Задача 2: визит к доктору");
    long long visit;
    if (!readDateTime("Дата и время визита (ДД.ММ.ГГГГ ЧЧ:ММ): ", false, NOW_MIN_YEAR,
                      NOW_MAX_YEAR, visit)) {
        return;
    }

    long long current = now();
    cout << "Сейчас: " << formatDateTime(current) << '\n';
    if (visit <= current) {
        cout << "Время визита уже прошло\n";
        return;
    }
    long long left = visit - current;
    bool morning = momentSeconds(visit) < 12 * 3600;
    cout << "До визита осталось " << left / 3600 << " ч " << left % 3600 / 60 << " мин\n";
    cout << "Визит "
         << (morning ? "в первой половине дня (до 12:00)" : "во второй половине дня") << '\n';
}

void task11() {
    task11Part1();
    task11Part2();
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

// Вариант 13
void task13Part1() {
    printTitle("Вариант 13. Задача 1: часы от начала месяца");
    long long moment;
    if (!readDateTime("Дата и время (ДД.ММ.ГГГГ ЧЧ:ММ): ", false, 1, 9999, moment)) {
        return;
    }
    long long hours = (momentDate(moment).day - 1) * 24 + momentSeconds(moment) / 3600;
    cout << "От начала месяца прошло полных часов: " << hours << '\n';
}

void task13Part2() {
    printTitle("Вариант 13. Задача 2: юбилейные даты");
    Date birth;
    if (!readDate("Дата рождения (ДД.ММ.ГГГГ): ", birth, NOW_MIN_YEAR, NOW_MAX_YEAR)) {
        return;
    }

    cout << "Возраст  Дата        День недели\n";
    for (int age = 5; age <= 100; age += 5) {
        Date jubilee = addMonths(birth, age * 12);
        int number = weekday(jubilee);
        cout << setfill(' ') << setw(7) << age << "  " << formatDate(jubilee) << "  " << number
             << " (" << WEEKDAYS[number - 1] << ")\n";
    }
}

void task13() {
    task13Part1();
    task13Part2();
}

// Варианты 14 и 15
void task14() {
    compareTimes(14);
    nextInspection(14);
}

void task15() {
    compareTimes(15);
    nextInspection(15);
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

// Вариант 17
void task17Part2() {
    printTitle("Вариант 17. Задача 2: контроль доступа");
    long long opening, closing, arrival;
    if (!readTime("Начало пропускного режима (ЧЧ:ММ): ", false, opening) ||
        !readTime("Окончание пропускного режима (ЧЧ:ММ): ", false, closing) ||
        !readTime("Время прибытия (ЧЧ:ММ): ", false, arrival)) {
        return;
    }

    bool allowed;
    if (opening == closing) {
        allowed = true;  // режим круглосуточный
    } else if (opening < closing) {
        allowed = opening <= arrival && arrival <= closing;
    } else {
        allowed = arrival >= opening || arrival <= closing;  // режим через полночь
    }
    cout << (allowed ? "Вход разрешён" : "Вход запрещён") << '\n';
}

void task17() {
    compareTimes(17);
    task17Part2();
}

// Вариант 18
void task18Part2() {
    printTitle("Вариант 18. Задача 2: сроки поставки");
    Date first, second;
    if (!readDate("Дата поставки первого поставщика (ДД.ММ.ГГГГ): ", first) ||
        !readDate("Дата поставки второго поставщика (ДД.ММ.ГГГГ): ", second)) {
        return;
    }

    long long difference = toDays(second) - toDays(first);
    if (difference == 0) {
        cout << "Поставки запланированы на один день: " << formatDate(first) << '\n';
    } else if (difference > 0) {
        cout << "Раньше поставит поставщик 1: " << formatDate(first) << '\n';
    } else {
        cout << "Раньше поставит поставщик 2: " << formatDate(second) << '\n';
    }
}

void task18() {
    compareTimes(18);
    task18Part2();
}

// Вариант 19
void task19Part2() {
    printTitle("Вариант 19. Задача 2: техническое обслуживание");
    Date planned, current;
    if (!readDate("Плановая дата ТО (ДД.ММ.ГГГГ): ", planned)) {
        return;
    }
    string text = readText("Текущая дата (ДД.ММ.ГГГГ, Enter — сегодня): ");
    if (text.empty()) {
        current = today();
    } else if (!parseDate(text, 1, 9999, current)) {
        cout << "Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от 1 до 9999\n";
        return;
    }

    long long days = toDays(planned) - toDays(current);
    if (days > 0) {
        cout << "Срок ещё не наступил: до ТО " << days << " дн.\n";
    } else if (days == 0) {
        cout << "Обслуживание назначено на сегодня\n";
    } else {
        cout << "Срок просрочен на " << -days << " дн.\n";
    }
}

void task19() {
    compareTimes(19);
    task19Part2();
}

// Вариант 20
void task20Part2() {
    printTitle("Вариант 20. Задача 2: окончание гарантии");
    Date sale;
    int days;
    if (!readDate("Дата продажи (ДД.ММ.ГГГГ): ", sale, NOW_MIN_YEAR, NOW_MAX_YEAR) ||
        !readInt("Гарантийный срок, дн.: ", 1, 3650, days)) {
        return;
    }
    cout << "Гарантия истекает: " << formatDate(fromDays(toDays(sale) + days)) << '\n';
}

void task20() {
    compareTimes(20);
    task20Part2();
}

int parseChoice(const string& line) {
    istringstream stream(line);
    int choice;
    char extra;
    if ((stream >> choice) && !(stream >> extra)) {
        return choice;
    }
    return -1;
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    while (true) {
        cout << "\n==================================================\n";
        cout << " 1. Месяцы между датами, стиральная машина\n";
        cout << " 2. Дата из частей, время работы программы\n";
        cout << " 3. Месяц словом, отчётный квартал\n";
        cout << " 4. Дни между датами, трамвай\n";
        cout << " 5. Дата с днём недели, бег на 3000 м\n";
        cout << " 6. Часы между временами, месяц в тексте\n";
        cout << " 7. Время am/pm, старт корабля\n";
        cout << " 8. Минуты от начала суток, гонка\n";
        cout << " 9. Части времени, будильник\n";
        cout << "10. Время a/p, микроволновка\n";
        cout << "11. Дни от начала года, визит к доктору\n";
        cout << "12. Миллисекунды между временами, каникулы\n";
        cout << "13. Часы от начала месяца, юбилеи\n";
        cout << "14. Раннее время, осмотр лифта\n";
        cout << "15. Раннее время, осмотр лифта\n";
        cout << "16. Раннее время, рабочая смена\n";
        cout << "17. Раннее время, пропускной режим\n";
        cout << "18. Раннее время, сроки поставки\n";
        cout << "19. Раннее время, техобслуживание\n";
        cout << "20. Раннее время, гарантийный срок\n";
        cout << " 0. Выход\n";
        cout << "==================================================\n";

        cout << "Номер варианта -> ";
        string line;
        if (!getline(cin, line)) {
            break;  // ввод закрыт: просто завершаем программу
        }

        int choice = parseChoice(line);
        if (choice == 0) {
            break;
        }

        cout << "\n";
        switch (choice) {
            case 1: task01(); break;
            case 2: task02(); break;
            case 3: task03(); break;
            case 4: task04(); break;
            case 5: task05(); break;
            case 6: task06(); break;
            case 7: task07(); break;
            case 8: task08(); break;
            case 9: task09(); break;
            case 10: task10(); break;
            case 11: task11(); break;
            case 12: task12(); break;
            case 13: task13(); break;
            case 14: task14(); break;
            case 15: task15(); break;
            case 16: task16(); break;
            case 17: task17(); break;
            case 18: task18(); break;
            case 19: task19(); break;
            case 20: task20(); break;
            default: cout << "Нет такого варианта\n";
        }
    }

    return 0;
}
