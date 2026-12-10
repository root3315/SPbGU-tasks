#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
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

const string LINE(56, '=');
const int MAX_RECORDS = 20;
const int DAY_SECONDS = 24 * 60 * 60;
const string WEEKDAYS[] = {"понедельник", "вторник", "среда",      "четверг",
                           "пятница",     "суббота", "воскресенье"};

// Дата и время хранятся числами: так структуру можно записать в файл одним блоком байт
struct Date {
    int day;
    int month;
    int year;
};

struct Time {
    int hours;
    int minutes;
    int seconds;
};

Date today() {
    time_t current = time(nullptr);
    tm local = *localtime(&current);
    return {local.tm_mday, local.tm_mon + 1, local.tm_year + 1900};
}

const Date TODAY = today();

bool isLeap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (month == 2 && isLeap(year)) ? 29 : days[month - 1];
}

// Порядковый номер дня, считая 01.01.0001 первым (это понедельник)
int dayNumber(const Date& date) {
    int pastYears = date.year - 1;
    int number = pastYears * 365 + pastYears / 4 - pastYears / 100 + pastYears / 400;
    for (int month = 1; month < date.month; ++month) {
        number += daysInMonth(date.year, month);
    }
    return number + date.day;
}

Date fromDayNumber(int number) {
    Date date{1, 1, number / 366 + 1};
    while (dayNumber({1, 1, date.year + 1}) <= number) {
        ++date.year;
    }
    number -= dayNumber(date) - 1;
    while (number > daysInMonth(date.year, date.month)) {
        number -= daysInMonth(date.year, date.month);
        ++date.month;
    }
    date.day = number;
    return date;
}

Date addDays(const Date& date, int days) {
    return fromDayNumber(dayNumber(date) + days);
}

Date daysAgo(int count) {
    return addDays(TODAY, -count);
}

int daysBetween(const Date& from, const Date& to) {
    return dayNumber(to) - dayNumber(from);
}

bool sameDate(const Date& first, const Date& second) {
    return dayNumber(first) == dayNumber(second);
}

// Номер дня недели: 1 — понедельник, 7 — воскресенье
int weekday(const Date& date) {
    return (dayNumber(date) - 1) % 7 + 1;
}

// Полных лет на дату day
int ageOn(const Date& birth, const Date& day) {
    bool beforeBirthday = day.month < birth.month ||
                          (day.month == birth.month && day.day < birth.day);
    return day.year - birth.year - (beforeBirthday ? 1 : 0);
}

int toSeconds(const Time& value) {
    return value.hours * 3600 + value.minutes * 60 + value.seconds;
}

// Секунды от start до end; если end меньше start, промежуток переходит через полночь
int duration(const Time& start, const Time& end) {
    return ((toSeconds(end) - toSeconds(start)) % DAY_SECONDS + DAY_SECONDS) % DAY_SECONDS;
}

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
        cout << '\n';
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

// Число вида 12, 12.5 или 12,5
bool parseReal(string text, double& value) {
    replace(text.begin(), text.end(), ',', '.');
    vector<string> parts = split(text, '.');
    if (parts.size() > 2) {
        return false;
    }
    for (const auto& part : parts) {
        if (!isNumber(part)) {
            return false;
        }
    }
    value = stod(text);
    return true;
}

// Дата ДД.ММ.ГГГГ или ДДММГГГГ
bool parseDate(string text, Date& date) {
    if (text.size() == 8 && isNumber(text)) {
        text = text.substr(0, 2) + '.' + text.substr(2, 2) + '.' + text.substr(4);
    }
    vector<int> parts;
    if (!parseParts(text, '.', 3, parts)) {
        return false;
    }
    int day = parts[0], month = parts[1], year = parts[2];
    if (year < 1900 || year > 2100 || month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return false;
    }
    date = {day, month, year};
    return true;
}

bool parseTime(const string& text, Time& value) {
    vector<int> parts;
    if (!parseParts(text, ':', 3, parts) || parts[0] > 23 || parts[1] > 59 || parts[2] > 59) {
        return false;
    }
    value = {parts[0], parts[1], parts[2]};
    return true;
}

// Число символов в строке UTF-8: байты продолжения (10xxxxxx) не считаются
size_t utf8Length(const string& text) {
    size_t count = 0;
    for (unsigned char symbol : text) {
        if ((symbol & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

// Строчные буквы для латиницы и кириллицы в UTF-8
string lowerText(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.size(); ++i) {
        unsigned char symbol = result[i];
        if (symbol >= 'A' && symbol <= 'Z') {
            result[i] = static_cast<char>(symbol - 'A' + 'a');
        } else if (symbol == 0xD0 && i + 1 < result.size()) {
            unsigned char next = result[i + 1];
            if (next >= 0x90 && next <= 0x9F) {  // А-П
                result[i + 1] = static_cast<char>(next + 0x20);
            } else if (next >= 0xA0 && next <= 0xAF) {  // Р-Я
                result[i] = static_cast<char>(0xD1);
                result[i + 1] = static_cast<char>(next - 0x20);
            } else if (next == 0x81) {  // Ё
                result[i] = static_cast<char>(0xD1);
                result[i + 1] = static_cast<char>(0x91);
            }
            ++i;
        }
    }
    return result;
}

bool endsWith(const string& text, const string& ending) {
    return text.size() >= ending.size() &&
           text.compare(text.size() - ending.size(), ending.size(), ending) == 0;
}

// Копирует строку в массив фиксированной длины (хвост массива уже заполнен нулями)
void setText(char* destination, size_t size, const string& text) {
    memcpy(destination, text.c_str(), min(text.size(), size - 1));
}

int readInt(const string& prompt, int low, int high) {
    while (true) {
        string text = readText(prompt);
        if (isNumber(text) && stoi(text) >= low && stoi(text) <= high) {
            return stoi(text);
        }
        cout << "Ошибка: нужно целое число от " << low << " до " << high << '\n';
    }
}

string fieldPrompt(const string& label) {
    return "  " + label + ": ";
}

void readIntField(const string& label, int low, int high, int& value) {
    value = readInt(fieldPrompt(label), low, high);
}

void readRealField(const string& label, int low, int high, double& value) {
    while (true) {
        string text = readText(fieldPrompt(label));
        if (parseReal(text, value) && value >= low && value <= high) {
            return;
        }
        cout << "Ошибка: нужно число от " << low << " до " << high << '\n';
    }
}

// Запрашивает строку и кладёт её в массив char[size]
void readTextField(const string& label, char* destination, size_t size) {
    size_t maxChars = (size - 1) / 2;  // русская буква занимает 2 байта
    while (true) {
        string text = readText(fieldPrompt(label));
        size_t length = utf8Length(text);
        if (length > 0 && length <= maxChars && text.size() < size) {
            setText(destination, size, text);
            return;
        }
        cout << "Ошибка: нужно от 1 до " << maxChars << " символов\n";
    }
}

// Запрашивает одно из допустимых значений и кладёт его в массив char[size]
void readChoiceField(const string& label, const vector<string>& choices, char* destination,
                     size_t size) {
    string hint, list;
    for (const auto& choice : choices) {
        hint += (hint.empty() ? "" : "/") + choice;
        list += (list.empty() ? "" : ", ") + choice;
    }
    while (true) {
        string text = lowerText(readText(fieldPrompt(label + " (" + hint + ")")));
        if (find(choices.begin(), choices.end(), text) != choices.end()) {
            setText(destination, size, text);
            return;
        }
        cout << "Ошибка: нужно одно из значений: " << list << '\n';
    }
}

void readDateField(const string& label, Date& date) {
    while (!parseDate(readText(fieldPrompt(label + " (ДД.ММ.ГГГГ)")), date)) {
        cout << "Ошибка: нужна дата ДД.ММ.ГГГГ или ДДММГГГГ, год от 1900 до 2100\n";
    }
}

void readTimeField(const string& label, Time& value) {
    while (!parseTime(readText(fieldPrompt(label + " (ЧЧ:ММ:СС)")), value)) {
        cout << "Ошибка: нужно время в виде ЧЧ:ММ:СС\n";
    }
}

Date readDate() {
    Date date;
    readDateField("Дата", date);
    return date;
}

void readDateInterval(Date& first, Date& last) {
    readDateField("Начальная дата", first);
    while (true) {
        readDateField("Конечная дата", last);
        if (dayNumber(last) >= dayNumber(first)) {
            return;
        }
        cout << "Ошибка: конечная дата раньше начальной\n";
    }
}

// Интервал времени в секундах от начала суток
void readTimeInterval(int& start, int& end) {
    Time value;
    readTimeField("Начало интервала", value);
    start = toSeconds(value);
    while (true) {
        readTimeField("Конец интервала", value);
        end = toSeconds(value);
        if (end >= start) {
            return;
        }
        cout << "Ошибка: конец интервала раньше начала\n";
    }
}

string padded(int value, int width) {
    ostringstream out;
    out << setfill('0') << setw(width) << value;
    return out.str();
}

string fixedText(double value, int digits = 2) {
    ostringstream out;
    out << fixed << setprecision(digits) << value;
    return out.str();
}

string formatDate(const Date& date) {
    return padded(date.day, 2) + '.' + padded(date.month, 2) + '.' + padded(date.year, 4);
}

string formatSeconds(int seconds) {
    return padded(seconds / 3600, 2) + ':' + padded(seconds / 60 % 60, 2) + ':' +
           padded(seconds % 60, 2);
}

string formatTime(const Time& value) {
    return formatSeconds(toSeconds(value));
}

string minutesText(int seconds) {
    return seconds % 60 == 0 ? to_string(seconds / 60) : fixedText(seconds / 60.0);
}

string endTimeText(const Time& start, int seconds) {
    int total = toSeconds(start) + seconds;
    string text = formatSeconds(total % DAY_SECONDS);
    return total >= DAY_SECONDS ? text + " (след. день)" : text;
}

string weekdayText(const Date& date) {
    int number = weekday(date);
    return to_string(number) + " (" + WEEKDAYS[number - 1] + ")";
}

// Ячейка таблицы, дополненная пробелами до ширины в символах (а не байтах)
string cell(const string& text, size_t width) {
    return text + string(width - utf8Length(text), ' ');
}

string trimRight(const string& text) {
    size_t end = text.find_last_not_of(' ');
    return end == string::npos ? "" : text.substr(0, end + 1);
}

void printRow(const vector<string>& row, const vector<size_t>& widths) {
    string line;
    for (size_t column = 0; column < row.size(); ++column) {
        line += (column > 0 ? "  " : "") + cell(row[column], widths[column]);
    }
    cout << trimRight(line) << '\n';
}

// Таблица с номерами строк; ширина столбцов подбирается по содержимому
void printTable(const vector<string>& headers, const vector<vector<string>>& rows) {
    vector<vector<string>> table{{"№"}};
    table[0].insert(table[0].end(), headers.begin(), headers.end());
    for (size_t i = 0; i < rows.size(); ++i) {
        table.push_back({to_string(i + 1)});
        table.back().insert(table.back().end(), rows[i].begin(), rows[i].end());
    }
    vector<size_t> widths(table[0].size(), 0);
    for (const auto& row : table) {
        for (size_t column = 0; column < row.size(); ++column) {
            widths[column] = max(widths[column], utf8Length(row[column]));
        }
    }
    size_t total = 2 * (widths.size() - 1);
    for (size_t width : widths) {
        total += width;
    }
    printRow(table[0], widths);
    cout << string(total, '-') << '\n';
    for (size_t i = 1; i < table.size(); ++i) {
        printRow(table[i], widths);
    }
}

// Записи таблицей; extra(record) добавляет к строке вычисленные столбцы
template <typename T>
void printRecords(vector<string> headers, const vector<T>& records,
                  vector<string> (*toRow)(const T&), const vector<string>& extraHeaders = {},
                  vector<string> (*extra)(const T&) = nullptr) {
    headers.insert(headers.end(), extraHeaders.begin(), extraHeaders.end());
    vector<vector<string>> rows;
    for (const auto& record : records) {
        rows.push_back(toRow(record));
        if (extra != nullptr) {
            vector<string> cells = extra(record);
            rows.back().insert(rows.back().end(), cells.begin(), cells.end());
        }
    }
    printTable(headers, rows);
}

template <typename T>
void printFound(const vector<string>& headers, const vector<T>& records,
                vector<string> (*toRow)(const T&), const string& emptyMessage,
                const vector<string>& extraHeaders = {},
                vector<string> (*extra)(const T&) = nullptr) {
    if (records.empty()) {
        cout << emptyMessage << '\n';
    } else {
        printRecords(headers, records, toRow, extraHeaders, extra);
    }
}

template <typename T>
bool writeRecords(const string& fileName, const vector<T>& records) {
    ofstream file(fileName, ios::binary);  // ios::binary — байты без преобразований
    if (!file) {
        cout << "Не удалось создать файл " << fileName << '\n';
        return false;
    }
    file.write(reinterpret_cast<const char*>(records.data()), records.size() * sizeof(T));
    if (!file) {
        cout << "Ошибка записи в файл " << fileName << '\n';
        return false;
    }
    return true;
}

template <typename T>
bool readRecords(const string& fileName, vector<T>& records) {
    ifstream file(fileName, ios::binary);
    if (!file) {
        cout << "Не удалось открыть файл " << fileName << '\n';
        return false;
    }
    records.clear();
    T record;
    while (file.read(reinterpret_cast<char*>(&record), sizeof(T))) {
        records.push_back(record);
    }
    return true;
}

// Проверка записи целиком: текст ошибки или пустая строка.
// Тип задан через структуру, чтобы вместо функции можно было передать nullptr
template <typename T>
struct RecordCheck {
    using Function = string (*)(const T&);
};

// Создаёт бинарный файл варианта (пример или ввод с клавиатуры) и читает записи из него.
// check(record) возвращает текст ошибки, если поля записи не согласуются друг с другом
template <typename T>
bool prepare(int variant, const string& title, const vector<T>& sample,
             void (*readRecord)(T&), typename RecordCheck<T>::Function check,
             vector<T>& records) {
    printTitle("Вариант " + to_string(variant) + ". " + title);
    int count = readInt("Сколько записей ввести (0 — записать пример): ", 0, MAX_RECORDS);
    records = sample;
    if (count > 0) {
        records.clear();
        while (static_cast<int>(records.size()) < count) {
            cout << "Запись " << records.size() + 1 << '\n';
            T record;
            readRecord(record);
            string error = check != nullptr ? check(record) : "";
            if (error.empty()) {
                records.push_back(record);
            } else {
                cout << "Ошибка: " << error << ". Введите запись заново\n";
            }
        }
    }

    string fileName = "variant_" + padded(variant, 2) + ".dat";
    if (!writeRecords(fileName, records)) {
        return false;
    }
    cout << "\nЗаписано в " << fileName << ": " << records.size() << " (по " << sizeof(T)
         << " байт)\n";
    if (!readRecords(fileName, records)) {
        return false;
    }
    cout << "Прочитано из файла: " << records.size() << "\n\n";
    return true;
}

// Новая запись с нулями во всех байтах, включая выравнивание: в файл не попадёт мусор
template <typename T>
T emptyRecord() {
    T record;
    memset(&record, 0, sizeof(T));
    return record;
}

string endAfterStart(const Time& start, const Time& end) {
    return toSeconds(end) > toSeconds(start) ? "" : "окончание должно быть позже начала";
}

string notInFuture(const Date& date) {
    return dayNumber(date) <= dayNumber(TODAY) ? "" : "дата не может быть позже сегодняшней";
}

// Вариант 1
struct RadioSession {
    char callSign[32];
    double frequency;
    Date date;
    Time start;
    Time end;
    int groups;
};

const vector<string> RADIO_HEADERS{"Позывной", "Частота, МГц", "Дата сеанса", "Начало",
                                   "Окончание", "Групп"};

RadioSession makeRadioSession(const string& callSign, double frequency, Date date, Time start,
                              Time end, int groups) {
    RadioSession session = emptyRecord<RadioSession>();
    setText(session.callSign, sizeof(session.callSign), callSign);
    session.frequency = frequency;
    session.date = date;
    session.start = start;
    session.end = end;
    session.groups = groups;
    return session;
}

void readRadioSession(RadioSession& session) {
    session = emptyRecord<RadioSession>();
    readTextField(RADIO_HEADERS[0], session.callSign, sizeof(session.callSign));
    readRealField(RADIO_HEADERS[1], 0, 100000, session.frequency);
    readDateField(RADIO_HEADERS[2], session.date);
    readTimeField(RADIO_HEADERS[3], session.start);
    readTimeField(RADIO_HEADERS[4], session.end);
    readIntField(RADIO_HEADERS[5], 0, 10000000, session.groups);
}

vector<string> radioRow(const RadioSession& session) {
    return {session.callSign,         fixedText(session.frequency, 3), formatDate(session.date),
            formatTime(session.start), formatTime(session.end),         to_string(session.groups)};
}

vector<string> radioSpeed(const RadioSession& session) {
    int seconds = duration(session.start, session.end);
    string speed = seconds > 0 ? fixedText(session.groups * 60.0 / seconds) : "—";
    return {formatSeconds(seconds), speed};
}

void task01() {
    vector<RadioSession> sample{
        makeRadioSession("RA3ABC", 145.5, {9, 12, 2026}, {10, 0, 0}, {10, 30, 0}, 450),
        makeRadioSession("UA9XYZ", 7.05, {9, 12, 2026}, {11, 15, 0}, {11, 45, 30}, 300),
        makeRadioSession("R2DE", 14.2, {9, 12, 2026}, {23, 50, 0}, {0, 20, 0}, 600),
        makeRadioSession("RA3ABC", 145.5, {10, 12, 2026}, {9, 0, 0}, {9, 20, 0}, 260),
        makeRadioSession("UB1KAA", 3.65, {9, 12, 2026}, {14, 0, 0}, {14, 5, 0}, 40)};
    vector<RadioSession> records;
    if (!prepare(1, "Сеансы радиоэфира", sample, readRadioSession, nullptr, records)) {
        return;
    }
    cout << "1) Скорость передачи групп в минуту по каждому сеансу\n";
    printRecords(RADIO_HEADERS, records, radioRow, {"Длительность", "Групп/мин"}, radioSpeed);
    cout << "\n2) Выход на связь в заданную дату и интервал времени\n";
    Date day = readDate();
    int start, end;
    readTimeInterval(start, end);
    vector<RadioSession> chosen;
    for (const auto& session : records) {
        int moment = toSeconds(session.start);
        if (sameDate(session.date, day) && moment >= start && moment <= end) {
            chosen.push_back(session);
        }
    }
    printFound(RADIO_HEADERS, chosen, radioRow, "В этот интервал на связь никто не выходил");
}

// Вариант 2
struct Employee {
    int number;
    char name[64];
    Date birth;
    char sex[8];
    Date hired;
    char position[48];
    double salary;
};

const vector<string> EMPLOYEES_HEADERS{"Таб. номер", "ФИО",       "Дата рождения", "Пол",
                                       "Дата приёма", "Должность", "Оклад, руб."};
const int LONG_SERVICE_YEARS = 30;

Employee makeEmployee(int number, const string& name, Date birth, const string& sex, Date hired,
                      const string& position, double salary) {
    Employee employee = emptyRecord<Employee>();
    employee.number = number;
    setText(employee.name, sizeof(employee.name), name);
    employee.birth = birth;
    setText(employee.sex, sizeof(employee.sex), sex);
    employee.hired = hired;
    setText(employee.position, sizeof(employee.position), position);
    employee.salary = salary;
    return employee;
}

void readEmployee(Employee& employee) {
    employee = emptyRecord<Employee>();
    readIntField(EMPLOYEES_HEADERS[0], 1, 999999, employee.number);
    readTextField(EMPLOYEES_HEADERS[1], employee.name, sizeof(employee.name));
    readDateField(EMPLOYEES_HEADERS[2], employee.birth);
    readChoiceField(EMPLOYEES_HEADERS[3], {"м", "ж"}, employee.sex, sizeof(employee.sex));
    readDateField(EMPLOYEES_HEADERS[4], employee.hired);
    readTextField(EMPLOYEES_HEADERS[5], employee.position, sizeof(employee.position));
    readRealField(EMPLOYEES_HEADERS[6], 0, 10000000, employee.salary);
}

string checkEmployee(const Employee& employee) {
    if (dayNumber(employee.birth) < dayNumber(employee.hired) &&
        dayNumber(employee.hired) <= dayNumber(TODAY)) {
        return "";
    }
    return "дата приёма должна быть позже даты рождения и не позже сегодняшней";
}

vector<string> employeeRow(const Employee& employee) {
    return {to_string(employee.number), employee.name,       formatDate(employee.birth),
            employee.sex,               formatDate(employee.hired), employee.position,
            fixedText(employee.salary)};
}

vector<string> employeeAgeAndDays(const Employee& employee) {
    return {to_string(ageOn(employee.birth, TODAY)),
            to_string(daysBetween(employee.hired, TODAY))};
}

vector<string> employeeAgeAndService(const Employee& employee) {
    return {to_string(ageOn(employee.birth, TODAY)), to_string(ageOn(employee.hired, TODAY))};
}

void task02() {
    vector<Employee> sample{
        makeEmployee(101, "Иванов Иван Петрович", {15, 3, 1962}, "м", {1, 9, 1988}, "инженер",
                     85000.0),
        makeEmployee(102, "Петрова Анна Сергеевна", {20, 7, 1968}, "ж", {10, 2, 1993},
                     "бухгалтер", 72000.0),
        makeEmployee(103, "Сидоров Олег Ильич", {5, 11, 1990}, "м", {1, 6, 2015}, "программист",
                     120000.0),
        makeEmployee(104, "Кузнецова Мария Ивановна", {30, 1, 1969}, "ж", {12, 4, 1999},
                     "экономист", 68000.0),
        makeEmployee(105, "Смирнов Павел Андреевич", {25, 12, 1966}, "м", {1, 3, 1990}, "мастер",
                     70000.0)};
    vector<Employee> records;
    if (!prepare(2, "Сотрудники предприятия", sample, readEmployee, checkEmployee, records)) {
        return;
    }
    cout << "1) Возраст и отработанные дни на " << formatDate(TODAY) << '\n';
    printRecords(EMPLOYEES_HEADERS, records, employeeRow, {"Возраст", "Отработано дней"},
                 employeeAgeAndDays);
    cout << "\n2) Пенсионеры (мужчины от 60, женщины от 55) со стажем от " << LONG_SERVICE_YEARS
         << " лет\n";
    vector<Employee> chosen;
    for (const auto& employee : records) {
        int pensionAge = string(employee.sex) == "м" ? 60 : 55;
        if (ageOn(employee.birth, TODAY) >= pensionAge &&
            ageOn(employee.hired, TODAY) >= LONG_SERVICE_YEARS) {
            chosen.push_back(employee);
        }
    }
    printFound(EMPLOYEES_HEADERS, chosen, employeeRow, "Таких сотрудников нет",
               {"Возраст", "Стаж, лет"}, employeeAgeAndService);
}

// Вариант 3
struct OnlineSession {
    char login[32];
    Date date;
    Time start;
    Time end;
    int received;
    int sent;
};

const vector<string> BILLING_HEADERS{"Логин", "Дата",        "Начало",
                                     "Конец", "Принято, Кб", "Отправлено, Кб"};
const int TRAFFIC_LIMIT_MB = 20;

OnlineSession makeOnlineSession(const string& login, Date date, Time start, Time end,
                                int received, int sent) {
    OnlineSession session = emptyRecord<OnlineSession>();
    setText(session.login, sizeof(session.login), login);
    session.date = date;
    session.start = start;
    session.end = end;
    session.received = received;
    session.sent = sent;
    return session;
}

void readOnlineSession(OnlineSession& session) {
    session = emptyRecord<OnlineSession>();
    readTextField(BILLING_HEADERS[0], session.login, sizeof(session.login));
    readDateField(BILLING_HEADERS[1], session.date);
    readTimeField(BILLING_HEADERS[2], session.start);
    readTimeField(BILLING_HEADERS[3], session.end);
    readIntField(BILLING_HEADERS[4], 0, 100000000, session.received);
    readIntField(BILLING_HEADERS[5], 0, 100000000, session.sent);
}

vector<string> onlineSessionRow(const OnlineSession& session) {
    return {session.login,           formatDate(session.date),    formatTime(session.start),
            formatTime(session.end), to_string(session.received), to_string(session.sent)};
}

double trafficMb(const OnlineSession& session) {
    return (session.received + session.sent) / 1024.0;
}

vector<string> sessionCells(const OnlineSession& session) {
    return {formatSeconds(duration(session.start, session.end)), fixedText(trafficMb(session))};
}

vector<string> trafficCell(const OnlineSession& session) {
    return {fixedText(trafficMb(session))};
}

void task03() {
    vector<OnlineSession> sample{
        makeOnlineSession("ivanov", {1, 12, 2026}, {8, 15, 0}, {9, 40, 30}, 15360, 2048),
        makeOnlineSession("petrova", {2, 12, 2026}, {22, 30, 0}, {1, 10, 0}, 40960, 5120),
        makeOnlineSession("ivanov", {5, 12, 2026}, {12, 0, 0}, {12, 20, 0}, 10240, 1024),
        makeOnlineSession("sidorov", {7, 12, 2026}, {19, 5, 10}, {21, 0, 0}, 25600, 512),
        makeOnlineSession("kuznetsov", {28, 11, 2026}, {10, 0, 0}, {11, 0, 0}, 51200, 1000)};
    vector<OnlineSession> records;
    if (!prepare(3, "Биллинг интернет-провайдера", sample, readOnlineSession, nullptr, records)) {
        return;
    }
    cout << "1) Длительность и трафик каждого сеанса\n";
    printRecords(BILLING_HEADERS, records, onlineSessionRow, {"Длительность", "Трафик, Мб"},
                 sessionCells);
    cout << "\n2) Сеансы с трафиком больше " << TRAFFIC_LIMIT_MB << " Мб за период\n";
    Date first, last;
    readDateInterval(first, last);
    vector<OnlineSession> chosen;
    for (const auto& session : records) {
        int day = dayNumber(session.date);
        if (day >= dayNumber(first) && day <= dayNumber(last) &&
            trafficMb(session) > TRAFFIC_LIMIT_MB) {
            chosen.push_back(session);
        }
    }
    printFound(BILLING_HEADERS, chosen, onlineSessionRow, "Таких сеансов нет", {"Трафик, Мб"},
               trafficCell);
}

// Вариант 4
struct Building {
    char company[48];
    char object[64];
    int area;
    Date start;
    Date plannedEnd;
    char state[24];
};

const vector<string> BUILDINGS_HEADERS{"Компания", "Объект",             "Площадь, м2",
                                       "Начало",   "Окончание по плану", "Состояние"};

Building makeBuilding(const string& company, const string& object, int area, Date start,
                      Date plannedEnd, const string& state) {
    Building building = emptyRecord<Building>();
    setText(building.company, sizeof(building.company), company);
    setText(building.object, sizeof(building.object), object);
    building.area = area;
    building.start = start;
    building.plannedEnd = plannedEnd;
    setText(building.state, sizeof(building.state), state);
    return building;
}

void readBuilding(Building& building) {
    building = emptyRecord<Building>();
    readTextField(BUILDINGS_HEADERS[0], building.company, sizeof(building.company));
    readTextField(BUILDINGS_HEADERS[1], building.object, sizeof(building.object));
    readIntField(BUILDINGS_HEADERS[2], 1, 10000000, building.area);
    readDateField(BUILDINGS_HEADERS[3], building.start);
    readDateField(BUILDINGS_HEADERS[4], building.plannedEnd);
    readChoiceField(BUILDINGS_HEADERS[5], {"строится", "сдан", "заморожен", "проект"},
                    building.state, sizeof(building.state));
}

string checkBuilding(const Building& building) {
    return dayNumber(building.plannedEnd) >= dayNumber(building.start)
               ? ""
               : "плановое окончание раньше начала";
}

vector<string> buildingRow(const Building& building) {
    return {building.company,          building.object,
            to_string(building.area),  formatDate(building.start),
            formatDate(building.plannedEnd), building.state};
}

vector<string> plannedDays(const Building& building) {
    return {to_string(daysBetween(building.start, building.plannedEnd))};
}

void task04() {
    int year = TODAY.year;
    vector<Building> sample{
        makeBuilding("СтройИнвест", "ЖК «Северный», корпус 1", 12500, {1, 3, year - 1},
                     {30, 11, year}, "строится"),
        makeBuilding("ГлавСтрой", "Школа на 800 мест", 9800, {15, 6, year - 1}, {1, 10, year},
                     "строится"),
        makeBuilding("СтройИнвест", "Торговый центр «Речной»", 21000, {1, 4, year - 2},
                     {20, 12, year}, "сдан"),
        makeBuilding("МегаДом", "Детский сад №5", 3200, {1, 2, year}, {31, 3, year + 1},
                     "строится"),
        makeBuilding("ГлавСтрой", "Поликлиника", 5400, {1, 9, year - 1}, {31, 12, year},
                     "заморожен")};
    vector<Building> records;
    if (!prepare(4, "Городское строительство", sample, readBuilding, checkBuilding, records)) {
        return;
    }
    cout << "1) Объекты и плановая продолжительность строительства\n";
    printRecords(BUILDINGS_HEADERS, records, buildingRow, {"Дней по плану"}, plannedDays);
    cout << "\n2) Строящиеся объекты со сдачей в IV квартале " << year << " года\n";
    int number = 0;
    for (const auto& building : records) {
        if (string(building.state) == "строится" && building.plannedEnd.year == year &&
            building.plannedEnd.month >= 10) {
            cout << "  " << ++number << ". " << building.object << " — до "
                 << formatDate(building.plannedEnd) << '\n';
        }
    }
    if (number == 0) {
        cout << "Таких объектов нет\n";
    }
}

// Вариант 5
struct Visit {
    char page[64];
    char ip[32];
    char browser[32];
    Date date;
    Time time;
};

const vector<string> VISITS_HEADERS{"Страница", "IP-адрес", "Браузер", "Дата", "Время"};
const string INDEX_PAGE = "index.php";

Visit makeVisit(const string& page, const string& ip, const string& browser, Date date,
                Time time) {
    Visit visit = emptyRecord<Visit>();
    setText(visit.page, sizeof(visit.page), page);
    setText(visit.ip, sizeof(visit.ip), ip);
    setText(visit.browser, sizeof(visit.browser), browser);
    visit.date = date;
    visit.time = time;
    return visit;
}

void readVisit(Visit& visit) {
    visit = emptyRecord<Visit>();
    readTextField(VISITS_HEADERS[0], visit.page, sizeof(visit.page));
    readTextField(VISITS_HEADERS[1], visit.ip, sizeof(visit.ip));
    readTextField(VISITS_HEADERS[2], visit.browser, sizeof(visit.browser));
    readDateField(VISITS_HEADERS[3], visit.date);
    readTimeField(VISITS_HEADERS[4], visit.time);
}

vector<string> visitRow(const Visit& visit) {
    return {visit.page, visit.ip, visit.browser, formatDate(visit.date), formatTime(visit.time)};
}

vector<string> visitWeekday(const Visit& visit) {
    return {weekdayText(visit.date)};
}

void task05() {
    vector<Visit> sample{makeVisit("/index.php", "192.168.1.10", "Chrome", daysAgo(1), {9, 15, 20}),
                         makeVisit("/catalog.php", "10.0.0.5", "Firefox", daysAgo(1), {10, 2, 0}),
                         makeVisit("/index.php", "172.16.0.3", "Edge", daysAgo(1), {14, 30, 45}),
                         makeVisit("/index.php", "192.168.1.11", "Safari", daysAgo(0), {9, 30, 0}),
                         makeVisit("/index.php", "10.0.0.7", "Yandex", daysAgo(2), {11, 0, 0}),
                         makeVisit("/index.php", "10.0.0.8", "Chrome", daysAgo(1), {21, 10, 5})};
    vector<Visit> records;
    if (!prepare(5, "Счётчик посещений сайта", sample, readVisit, nullptr, records)) {
        return;
    }
    cout << "1) Все посещения с днём недели (1 — понедельник)\n";
    printRecords(VISITS_HEADERS, records, visitRow, {"День недели"}, visitWeekday);
    Date yesterday = daysAgo(1);
    cout << "\n2) Посещения " << INDEX_PAGE << " вчера (" << formatDate(yesterday)
         << ") в интервал времени\n";
    int start, end;
    readTimeInterval(start, end);
    vector<Visit> chosen;
    for (const auto& visit : records) {
        int moment = toSeconds(visit.time);
        if (endsWith(lowerText(visit.page), INDEX_PAGE) && sameDate(visit.date, yesterday) &&
            moment >= start && moment <= end) {
            chosen.push_back(visit);
        }
    }
    printFound(VISITS_HEADERS, chosen, visitRow, "Таких посещений нет");
}

// Вариант 6
struct Product {
    char name[48];
    char maker[48];
    Date produced;
    int shelfLife;
    double price;
};

const vector<string> PRODUCTS_HEADERS{"Товар", "Производитель", "Дата производства",
                                      "Срок годности, сут.", "Цена, руб."};

Product makeProduct(const string& name, const string& maker, Date produced, int shelfLife,
                    double price) {
    Product product = emptyRecord<Product>();
    setText(product.name, sizeof(product.name), name);
    setText(product.maker, sizeof(product.maker), maker);
    product.produced = produced;
    product.shelfLife = shelfLife;
    product.price = price;
    return product;
}

void readProduct(Product& product) {
    product = emptyRecord<Product>();
    readTextField(PRODUCTS_HEADERS[0], product.name, sizeof(product.name));
    readTextField(PRODUCTS_HEADERS[1], product.maker, sizeof(product.maker));
    readDateField(PRODUCTS_HEADERS[2], product.produced);
    readIntField(PRODUCTS_HEADERS[3], 1, 36500, product.shelfLife);
    readRealField(PRODUCTS_HEADERS[4], 0, 10000000, product.price);
}

vector<string> productRow(const Product& product) {
    return {product.name, product.maker, formatDate(product.produced),
            to_string(product.shelfLife), fixedText(product.price)};
}

vector<string> expiryDate(const Product& product) {
    return {formatDate(addDays(product.produced, product.shelfLife))};
}

void task06() {
    vector<Product> sample{makeProduct("Молоко", "Простоквашино", daysAgo(5), 10, 89.9),
                           makeProduct("Сыр", "Сыроварня", daysAgo(40), 60, 650.0),
                           makeProduct("Хлеб", "Хлебозавод №1", daysAgo(1), 3, 45.5),
                           makeProduct("Тушёнка", "Главпродукт", daysAgo(400), 1095, 120.0),
                           makeProduct("Йогурт", "Молочный двор", daysAgo(12), 30, 55.0)};
    vector<Product> records;
    if (!prepare(6, "Продуктовый магазин", sample, readProduct, nullptr, records)) {
        return;
    }
    cout << "1) Продукты с датой окончания срока годности\n";
    printRecords(PRODUCTS_HEADERS, records, productRow, {"Годен до"}, expiryDate);
    cout << "\n2) Товары, произведённые в указанном месяце " << TODAY.year << " года\n";
    int month = readInt(fieldPrompt("Номер месяца"), 1, 12);
    vector<Product> chosen;
    for (const auto& product : records) {
        if (product.produced.year == TODAY.year && product.produced.month == month) {
            chosen.push_back(product);
        }
    }
    printFound(PRODUCTS_HEADERS, chosen, productRow, "Таких товаров нет");
}

// Вариант 7
struct Exam {
    Date date;
    char subject[64];
    char teacher[64];
    char group[24];
    char room[24];
    Time start;
    Time end;
};

const vector<string> EXAMS_HEADERS{"Дата",      "Предмет", "Преподаватель", "Группа",
                                   "Аудитория", "Начало",  "Окончание"};
const int NOON = 12 * 3600;

Exam makeExam(Date date, const string& subject, const string& teacher, const string& group,
              const string& room, Time start, Time end) {
    Exam exam = emptyRecord<Exam>();
    exam.date = date;
    setText(exam.subject, sizeof(exam.subject), subject);
    setText(exam.teacher, sizeof(exam.teacher), teacher);
    setText(exam.group, sizeof(exam.group), group);
    setText(exam.room, sizeof(exam.room), room);
    exam.start = start;
    exam.end = end;
    return exam;
}

void readExam(Exam& exam) {
    exam = emptyRecord<Exam>();
    readDateField(EXAMS_HEADERS[0], exam.date);
    readTextField(EXAMS_HEADERS[1], exam.subject, sizeof(exam.subject));
    readTextField(EXAMS_HEADERS[2], exam.teacher, sizeof(exam.teacher));
    readTextField(EXAMS_HEADERS[3], exam.group, sizeof(exam.group));
    readTextField(EXAMS_HEADERS[4], exam.room, sizeof(exam.room));
    readTimeField(EXAMS_HEADERS[5], exam.start);
    readTimeField(EXAMS_HEADERS[6], exam.end);
}

string checkExam(const Exam& exam) {
    return endAfterStart(exam.start, exam.end);
}

vector<string> examRow(const Exam& exam) {
    return {formatDate(exam.date), exam.subject, exam.teacher, exam.group, exam.room,
            formatTime(exam.start), formatTime(exam.end)};
}

vector<string> examWeekday(const Exam& exam) {
    return {weekdayText(exam.date)};
}

void task07() {
    vector<Exam> sample{
        makeExam({21, 12, 2026}, "Математический анализ", "Иванов И. И.", "24.Б01", "305",
                 {9, 0, 0}, {12, 0, 0}),
        makeExam({21, 12, 2026}, "Физика", "Петров П. П.", "24.Б02", "210", {13, 0, 0},
                 {16, 0, 0}),
        makeExam({21, 12, 2026}, "Программирование", "Сидорова А. В.", "24.Б03", "101",
                 {10, 30, 0}, {13, 30, 0}),
        makeExam({24, 12, 2026}, "Алгебра", "Кузнецов К. К.", "24.Б01", "305", {9, 0, 0},
                 {12, 0, 0}),
        makeExam({26, 12, 2026}, "История", "Смирнова О. Н.", "24.Б02", "412", {11, 0, 0},
                 {13, 0, 0})};
    vector<Exam> records;
    if (!prepare(7, "Расписание сессии", sample, readExam, checkExam, records)) {
        return;
    }
    cout << "1) Экзамены с днём недели (1 — понедельник)\n";
    printRecords(EXAMS_HEADERS, records, examRow, {"День недели"}, examWeekday);
    cout << "\n2) Экзамены в первой половине дня (начало до 12:00)\n";
    Date day = readDate();
    vector<Exam> chosen;
    for (const auto& exam : records) {
        if (sameDate(exam.date, day) && toSeconds(exam.start) < NOON) {
            chosen.push_back(exam);
        }
    }
    printFound(EXAMS_HEADERS, chosen, examRow, "Таких экзаменов нет");
}

// Вариант 8
struct Train {
    char number[16];
    char from[48];
    Time departure;
    char to[48];
    Time arrival;
};

const vector<string> TRAINS_HEADERS{"№ поезда", "Отправление из", "Время отправления",
                                    "Прибытие в", "Время прибытия"};
const string DEPARTURE_CITY = "киев";

Train makeTrain(const string& number, const string& from, Time departure, const string& to,
                Time arrival) {
    Train train = emptyRecord<Train>();
    setText(train.number, sizeof(train.number), number);
    setText(train.from, sizeof(train.from), from);
    train.departure = departure;
    setText(train.to, sizeof(train.to), to);
    train.arrival = arrival;
    return train;
}

void readTrain(Train& train) {
    train = emptyRecord<Train>();
    readTextField(TRAINS_HEADERS[0], train.number, sizeof(train.number));
    readTextField(TRAINS_HEADERS[1], train.from, sizeof(train.from));
    readTimeField(TRAINS_HEADERS[2], train.departure);
    readTextField(TRAINS_HEADERS[3], train.to, sizeof(train.to));
    readTimeField(TRAINS_HEADERS[4], train.arrival);
}

vector<string> trainRow(const Train& train) {
    return {train.number, train.from, formatTime(train.departure), train.to,
            formatTime(train.arrival)};
}

vector<string> travelTime(const Train& train) {
    return {formatSeconds(duration(train.departure, train.arrival))};
}

void task08() {
    vector<Train> sample{makeTrain("001К", "Киев", {21, 5, 0}, "Львов", {6, 40, 0}),
                         makeTrain("092Л", "Киев", {7, 30, 0}, "Одесса", {15, 10, 30}),
                         makeTrain("045Ш", "Харьков", {13, 0, 0}, "Киев", {20, 45, 0}),
                         makeTrain("105Д", "Киев", {14, 20, 0}, "Днепр", {22, 5, 0}),
                         makeTrain("063О", "Одесса", {23, 10, 0}, "Киев", {7, 5, 0})};
    vector<Train> records;
    if (!prepare(8, "Расписание поездов", sample, readTrain, nullptr, records)) {
        return;
    }
    cout << "1) Поезда со временем в пути\n";
    printRecords(TRAINS_HEADERS, records, trainRow, {"В пути"}, travelTime);
    cout << "\n2) Поезда из Киева с отправлением в интервал времени\n";
    int start, end;
    readTimeInterval(start, end);
    vector<Train> chosen;
    for (const auto& train : records) {
        int moment = toSeconds(train.departure);
        if (lowerText(train.from) == DEPARTURE_CITY && moment >= start && moment <= end) {
            chosen.push_back(train);
        }
    }
    printFound(TRAINS_HEADERS, chosen, trainRow, "Таких поездов нет");
}

// Вариант 9
struct Event {
    char application[48];
    char level[32];
    int code;
    Date date;
    Time time;
};

const vector<string> EVENTS_HEADERS{"Приложение", "Уровень", "Код", "Дата", "Время"};

Event makeEvent(const string& application, const string& level, int code, Date date,
                Time time) {
    Event event = emptyRecord<Event>();
    setText(event.application, sizeof(event.application), application);
    setText(event.level, sizeof(event.level), level);
    event.code = code;
    event.date = date;
    event.time = time;
    return event;
}

void readEvent(Event& event) {
    event = emptyRecord<Event>();
    readTextField(EVENTS_HEADERS[0], event.application, sizeof(event.application));
    readChoiceField(EVENTS_HEADERS[1], {"ошибка", "предупреждение", "сведения"}, event.level,
                    sizeof(event.level));
    readIntField(EVENTS_HEADERS[2], 0, 65535, event.code);
    readDateField(EVENTS_HEADERS[3], event.date);
    readTimeField(EVENTS_HEADERS[4], event.time);
}

string checkEvent(const Event& event) {
    return notInFuture(event.date);
}

vector<string> eventRow(const Event& event) {
    return {event.application, event.level, to_string(event.code), formatDate(event.date),
            formatTime(event.time)};
}

vector<string> eventAge(const Event& event) {
    return {to_string(daysBetween(event.date, TODAY))};
}

void task09() {
    vector<Event> sample{
        makeEvent("Microsoft Office", "ошибка", 1000, daysAgo(3), {10, 15, 30}),
        makeEvent("Windows Update", "предупреждение", 20, daysAgo(3), {11, 0, 0}),
        makeEvent("Service Control Manager", "ошибка", 7031, daysAgo(3), {23, 59, 59}),
        makeEvent("Chrome", "сведения", 0, daysAgo(1), {8, 0, 0}),
        makeEvent("Defender", "ошибка", 1116, daysAgo(10), {14, 22, 10})};
    vector<Event> records;
    if (!prepare(9, "Журнал событий Windows", sample, readEvent, checkEvent, records)) {
        return;
    }
    cout << "1) События и сколько дней прошло на " << formatDate(TODAY) << '\n';
    printRecords(EVENTS_HEADERS, records, eventRow, {"Прошло дней"}, eventAge);
    cout << "\n2) Ошибки за указанную дату\n";
    Date day = readDate();
    vector<Event> chosen;
    for (const auto& event : records) {
        if (string(event.level) == "ошибка" && sameDate(event.date, day)) {
            chosen.push_back(event);
        }
    }
    printFound(EVENTS_HEADERS, chosen, eventRow, "Ошибок за эту дату нет");
}

// Вариант 10
struct Attendance {
    Date date;
    char name[64];
    char position[48];
    Time arrival;
    Time departure;
};

const vector<string> ATTENDANCE_HEADERS{"Дата", "ФИО", "Должность", "Приход", "Уход"};

Attendance makeAttendance(Date date, const string& name, const string& position, Time arrival,
                          Time departure) {
    Attendance attendance = emptyRecord<Attendance>();
    attendance.date = date;
    setText(attendance.name, sizeof(attendance.name), name);
    setText(attendance.position, sizeof(attendance.position), position);
    attendance.arrival = arrival;
    attendance.departure = departure;
    return attendance;
}

void readAttendance(Attendance& attendance) {
    attendance = emptyRecord<Attendance>();
    readDateField(ATTENDANCE_HEADERS[0], attendance.date);
    readTextField(ATTENDANCE_HEADERS[1], attendance.name, sizeof(attendance.name));
    readTextField(ATTENDANCE_HEADERS[2], attendance.position, sizeof(attendance.position));
    readTimeField(ATTENDANCE_HEADERS[3], attendance.arrival);
    readTimeField(ATTENDANCE_HEADERS[4], attendance.departure);
}

string checkAttendance(const Attendance& attendance) {
    return endAfterStart(attendance.arrival, attendance.departure);
}

vector<string> attendanceRow(const Attendance& attendance) {
    return {formatDate(attendance.date), attendance.name, attendance.position,
            formatTime(attendance.arrival), formatTime(attendance.departure)};
}

vector<string> hoursAtWork(const Attendance& attendance) {
    int seconds = toSeconds(attendance.departure) - toSeconds(attendance.arrival);
    return {fixedText(seconds / 3600.0)};
}

void task10() {
    vector<Attendance> sample{
        makeAttendance({9, 12, 2026}, "Иванов И. И.", "инженер", {8, 55, 10}, {18, 2, 0}),
        makeAttendance({9, 12, 2026}, "Петрова А. С.", "бухгалтер", {12, 30, 0}, {17, 0, 0}),
        makeAttendance({9, 12, 2026}, "Сидоров О. И.", "программист", {10, 0, 0}, {19, 30, 0}),
        makeAttendance({10, 12, 2026}, "Кузнецова М. И.", "экономист", {13, 5, 0}, {18, 0, 0}),
        makeAttendance({9, 12, 2026}, "Смирнов П. А.", "мастер", {12, 0, 0}, {20, 0, 0})};
    vector<Attendance> records;
    if (!prepare(10, "Учёт посещения работы", sample, readAttendance, checkAttendance,
                 records)) {
        return;
    }
    cout << "1) Записи с количеством часов на работе\n";
    printRecords(ATTENDANCE_HEADERS, records, attendanceRow, {"Часов"}, hoursAtWork);
    cout << "\n2) Пришедшие во второй половине дня (после 12:00)\n";
    Date day = readDate();
    vector<Attendance> chosen;
    for (const auto& attendance : records) {
        if (sameDate(attendance.date, day) && toSeconds(attendance.arrival) > NOON) {
            chosen.push_back(attendance);
        }
    }
    printFound(ATTENDANCE_HEADERS, chosen, attendanceRow, "Таких сотрудников нет");
}

// Вариант 11
struct Show {
    char cinema[48];
    Date date;
    char film[64];
    char genre[32];
    Time start;
    int minutes;
};

const vector<string> SHOWS_HEADERS{"Кинотеатр", "Дата",   "Фильм",
                                   "Жанр",      "Начало", "Длительность, мин"};

Show makeShow(const string& cinema, Date date, const string& film, const string& genre,
              Time start, int minutes) {
    Show show = emptyRecord<Show>();
    setText(show.cinema, sizeof(show.cinema), cinema);
    show.date = date;
    setText(show.film, sizeof(show.film), film);
    setText(show.genre, sizeof(show.genre), genre);
    show.start = start;
    show.minutes = minutes;
    return show;
}

void readShow(Show& show) {
    show = emptyRecord<Show>();
    readTextField(SHOWS_HEADERS[0], show.cinema, sizeof(show.cinema));
    readDateField(SHOWS_HEADERS[1], show.date);
    readTextField(SHOWS_HEADERS[2], show.film, sizeof(show.film));
    readTextField(SHOWS_HEADERS[3], show.genre, sizeof(show.genre));
    readTimeField(SHOWS_HEADERS[4], show.start);
    readIntField(SHOWS_HEADERS[5], 1, 600, show.minutes);
}

vector<string> showRow(const Show& show) {
    return {show.cinema, formatDate(show.date), show.film, show.genre, formatTime(show.start),
            to_string(show.minutes)};
}

vector<string> showEnd(const Show& show) {
    return {endTimeText(show.start, show.minutes * 60)};
}

vector<string> showWeekday(const Show& show) {
    return {weekdayText(show.date)};
}

void task11() {
    vector<Show> sample{
        makeShow("Аврора", {12, 12, 2026}, "Зимняя сказка", "драма", {19, 30, 0}, 157),
        makeShow("Аврора", {11, 12, 2026}, "Город огней", "комедия", {21, 0, 0}, 110),
        makeShow("Пик", {13, 12, 2026}, "Ночной экспресс", "триллер", {23, 10, 0}, 125),
        makeShow("Нева", {14, 12, 2026}, "Тихая гавань", "мелодрама", {18, 0, 0}, 95),
        makeShow("Нева", {13, 12, 2026}, "Последний рейс", "приключения", {11, 0, 0}, 100)};
    vector<Show> records;
    if (!prepare(11, "Афиша кинотеатра", sample, readShow, nullptr, records)) {
        return;
    }
    cout << "1) Время окончания каждого сеанса\n";
    printRecords(SHOWS_HEADERS, records, showRow, {"Окончание"}, showEnd);
    cout << "\n2) Фильмы в выходные (суббота и воскресенье)\n";
    vector<Show> chosen;
    for (const auto& show : records) {
        if (weekday(show.date) >= 6) {
            chosen.push_back(show);
        }
    }
    printFound(SHOWS_HEADERS, chosen, showRow, "В выходные сеансов нет", {"День недели"},
               showWeekday);
}

// Вариант 12
struct Mail {
    char sender[64];
    char receiver[64];
    Date date;
    Time time;
    int size;
};

const vector<string> MAILS_HEADERS{"Отправитель", "Получатель", "Дата", "Время", "Размер, Кб"};

Mail makeMail(const string& sender, const string& receiver, Date date, Time time, int size) {
    Mail mail = emptyRecord<Mail>();
    setText(mail.sender, sizeof(mail.sender), sender);
    setText(mail.receiver, sizeof(mail.receiver), receiver);
    mail.date = date;
    mail.time = time;
    mail.size = size;
    return mail;
}

void readMail(Mail& mail) {
    mail = emptyRecord<Mail>();
    readTextField(MAILS_HEADERS[0], mail.sender, sizeof(mail.sender));
    readTextField(MAILS_HEADERS[1], mail.receiver, sizeof(mail.receiver));
    readDateField(MAILS_HEADERS[2], mail.date);
    readTimeField(MAILS_HEADERS[3], mail.time);
    readIntField(MAILS_HEADERS[4], 0, 10000000, mail.size);
}

string checkMail(const Mail& mail) {
    return notInFuture(mail.date);
}

vector<string> mailRow(const Mail& mail) {
    return {mail.sender, mail.receiver, formatDate(mail.date), formatTime(mail.time),
            to_string(mail.size)};
}

vector<string> mailAge(const Mail& mail) {
    return {to_string(daysBetween(mail.date, TODAY))};
}

void task12() {
    vector<Mail> sample{
        makeMail("ivanov@mail.ru", "petrov@yandex.ru", daysAgo(2), {9, 15, 0}, 120),
        makeMail("sidorova@gmail.com", "ivanov@mail.ru", daysAgo(2), {13, 40, 20}, 2048),
        makeMail("petrov@yandex.ru", "smirnov@mail.ru", daysAgo(5), {10, 0, 0}, 56),
        makeMail("kuznetsov@inbox.ru", "sidorova@gmail.com", daysAgo(2), {18, 5, 30}, 15),
        makeMail("ivanov@mail.ru", "kuznetsov@inbox.ru", daysAgo(0), {8, 30, 0}, 300)};
    vector<Mail> records;
    if (!prepare(12, "Статистика почтового сервера", sample, readMail, checkMail, records)) {
        return;
    }
    cout << "1) Сообщения и сколько дней прошло с отправки на " << formatDate(TODAY) << '\n';
    printRecords(MAILS_HEADERS, records, mailRow, {"Прошло дней"}, mailAge);
    cout << "\n2) Отправители в указанную дату и интервал времени\n";
    Date day = readDate();
    int start, end;
    readTimeInterval(start, end);
    vector<Mail> chosen;
    for (const auto& mail : records) {
        int moment = toSeconds(mail.time);
        if (sameDate(mail.date, day) && moment >= start && moment <= end) {
            chosen.push_back(mail);
        }
    }
    printFound(MAILS_HEADERS, chosen, mailRow, "В этот интервал сообщений не отправляли");
}

// Вариант 13
struct Maintenance {
    char channel[48];
    Date date;
    Time start;
    Time end;
};

const vector<string> MAINTENANCE_HEADERS{"Канал", "Дата профилактики", "Начало", "Окончание"};
const int NIGHT_START = 22 * 3600;
const int NIGHT_END = 6 * 3600;

Maintenance makeMaintenance(const string& channel, Date date, Time start, Time end) {
    Maintenance maintenance = emptyRecord<Maintenance>();
    setText(maintenance.channel, sizeof(maintenance.channel), channel);
    maintenance.date = date;
    maintenance.start = start;
    maintenance.end = end;
    return maintenance;
}

void readMaintenance(Maintenance& maintenance) {
    maintenance = emptyRecord<Maintenance>();
    readTextField(MAINTENANCE_HEADERS[0], maintenance.channel, sizeof(maintenance.channel));
    readDateField(MAINTENANCE_HEADERS[1], maintenance.date);
    readTimeField(MAINTENANCE_HEADERS[2], maintenance.start);
    readTimeField(MAINTENANCE_HEADERS[3], maintenance.end);
}

vector<string> maintenanceRow(const Maintenance& maintenance) {
    return {maintenance.channel, formatDate(maintenance.date), formatTime(maintenance.start),
            formatTime(maintenance.end)};
}

vector<string> maintenanceMinutes(const Maintenance& maintenance) {
    return {minutesText(duration(maintenance.start, maintenance.end))};
}

void task13() {
    vector<Maintenance> sample{
        makeMaintenance("Первый городской", {15, 12, 2026}, {1, 0, 0}, {5, 30, 0}),
        makeMaintenance("Спорт-плюс", {16, 12, 2026}, {22, 30, 0}, {2, 0, 0}),
        makeMaintenance("Новости 24", {17, 12, 2026}, {10, 0, 0}, {12, 15, 30}),
        makeMaintenance("Кино ТВ", {18, 12, 2026}, {6, 0, 0}, {8, 0, 0}),
        makeMaintenance("Музыка", {19, 12, 2026}, {21, 59, 59}, {23, 0, 0})};
    vector<Maintenance> records;
    if (!prepare(13, "Профилактика на телестудии", sample, readMaintenance, nullptr, records)) {
        return;
    }
    cout << "1) Каналы с длительностью профилактики в минутах\n";
    printRecords(MAINTENANCE_HEADERS, records, maintenanceRow, {"Минут"}, maintenanceMinutes);
    cout << "\n2) Профилактика с началом ночью (с 22:00 до 6:00)\n";
    vector<Maintenance> chosen;
    for (const auto& maintenance : records) {
        int start = toSeconds(maintenance.start);
        if (start >= NIGHT_START || start < NIGHT_END) {
            chosen.push_back(maintenance);
        }
    }
    printFound(MAINTENANCE_HEADERS, chosen, maintenanceRow, "Ночных профилактик нет");
}

// Вариант 14
struct Student {
    int number;
    char name[64];
    int day;
    int month;
    int age;
};

const vector<string> STUDENTS_HEADERS{"№ п/п", "ФИО", "День рождения", "Месяц рождения",
                                      "Возраст"};

Student makeStudent(int number, const string& name, Date birth) {
    Student student = emptyRecord<Student>();
    student.number = number;
    setText(student.name, sizeof(student.name), name);
    student.day = birth.day;
    student.month = birth.month;
    student.age = ageOn(birth, TODAY);
    return student;
}

void readStudent(Student& student) {
    student = emptyRecord<Student>();
    readIntField(STUDENTS_HEADERS[0], 1, 1000, student.number);
    readTextField(STUDENTS_HEADERS[1], student.name, sizeof(student.name));
    readIntField(STUDENTS_HEADERS[2], 1, 31, student.day);
    readIntField(STUDENTS_HEADERS[3], 1, 12, student.month);
    readIntField(STUDENTS_HEADERS[4], 1, 120, student.age);
}

// Год рождения по дню, месяцу и возрасту: если день рождения ещё не наступил, на год раньше
int birthYear(const Student& student) {
    bool hadBirthday = student.month < TODAY.month ||
                       (student.month == TODAY.month && student.day <= TODAY.day);
    return TODAY.year - student.age - (hadBirthday ? 0 : 1);
}

string checkStudent(const Student& student) {
    return student.day <= daysInMonth(birthYear(student), student.month)
               ? ""
               : "такой даты рождения при этом возрасте нет";
}

Date birthDate(const Student& student) {
    return {student.day, student.month, birthYear(student)};
}

vector<string> studentRow(const Student& student) {
    return {to_string(student.number), student.name, to_string(student.day),
            to_string(student.month), to_string(student.age)};
}

vector<string> birthDateAndWeekday(const Student& student) {
    return {formatDate(birthDate(student)), weekdayText(birthDate(student))};
}

vector<string> birthDateCell(const Student& student) {
    return {formatDate(birthDate(student))};
}

void task14() {
    vector<Student> sample{makeStudent(1, "Алексеев Артём", {29, 2, 2004}),
                           makeStudent(2, "Белова Дарья", {15, 6, 2005}),
                           makeStudent(3, "Волков Никита", {1, 9, 2006}),
                           makeStudent(4, "Громова Елена", {31, 12, 2004}),
                           makeStudent(5, "Давыдов Илья", {10, 1, 2008})};
    vector<Student> records;
    if (!prepare(14, "Список группы студентов", sample, readStudent, checkStudent, records)) {
        return;
    }
    cout << "1) Полная дата рождения и день недели (1 — понедельник)\n";
    printRecords(STUDENTS_HEADERS, records, studentRow, {"Дата рождения", "День недели"},
                 birthDateAndWeekday);
    cout << "\n2) Студенты, родившиеся в високосный год\n";
    vector<Student> chosen;
    for (const auto& student : records) {
        if (isLeap(birthYear(student))) {
            chosen.push_back(student);
        }
    }
    printFound(STUDENTS_HEADERS, chosen, studentRow, "Таких студентов нет", {"Дата рождения"},
               birthDateCell);
}

// Вариант 15
struct Delivery {
    int number;
    char courier[64];
    Date date;
    Time departure;
    Time handed;
};

const vector<string> DELIVERIES_HEADERS{"№ доставки", "Курьер", "Дата", "Выезд", "Вручение"};
const int DEADLINE = 14 * 3600;

Delivery makeDelivery(int number, const string& courier, Date date, Time departure,
                      Time handed) {
    Delivery delivery = emptyRecord<Delivery>();
    delivery.number = number;
    setText(delivery.courier, sizeof(delivery.courier), courier);
    delivery.date = date;
    delivery.departure = departure;
    delivery.handed = handed;
    return delivery;
}

void readDelivery(Delivery& delivery) {
    delivery = emptyRecord<Delivery>();
    readIntField(DELIVERIES_HEADERS[0], 1, 999999, delivery.number);
    readTextField(DELIVERIES_HEADERS[1], delivery.courier, sizeof(delivery.courier));
    readDateField(DELIVERIES_HEADERS[2], delivery.date);
    readTimeField(DELIVERIES_HEADERS[3], delivery.departure);
    readTimeField(DELIVERIES_HEADERS[4], delivery.handed);
}

string checkDelivery(const Delivery& delivery) {
    return endAfterStart(delivery.departure, delivery.handed);
}

vector<string> deliveryRow(const Delivery& delivery) {
    return {to_string(delivery.number), delivery.courier, formatDate(delivery.date),
            formatTime(delivery.departure), formatTime(delivery.handed)};
}

vector<string> deliveryMinutes(const Delivery& delivery) {
    return {minutesText(toSeconds(delivery.handed) - toSeconds(delivery.departure))};
}

void task15() {
    vector<Delivery> sample{
        makeDelivery(1001, "Орлов Сергей", {9, 12, 2026}, {9, 0, 0}, {9, 45, 0}),
        makeDelivery(1002, "Лебедева Ольга", {9, 12, 2026}, {12, 30, 0}, {14, 0, 0}),
        makeDelivery(1003, "Орлов Сергей", {9, 12, 2026}, {11, 10, 0}, {13, 59, 59}),
        makeDelivery(1004, "Зайцев Максим", {10, 12, 2026}, {8, 0, 0}, {8, 37, 30}),
        makeDelivery(1005, "Лебедева Ольга", {9, 12, 2026}, {15, 0, 0}, {16, 20, 0})};
    vector<Delivery> records;
    if (!prepare(15, "Курьерская служба", sample, readDelivery, checkDelivery, records)) {
        return;
    }
    cout << "1) Доставки со временем выполнения в минутах\n";
    printRecords(DELIVERIES_HEADERS, records, deliveryRow, {"Минут"}, deliveryMinutes);
    cout << "\n2) Доставки, завершённые до 14:00 указанной даты\n";
    Date day = readDate();
    vector<Delivery> chosen;
    for (const auto& delivery : records) {
        if (sameDate(delivery.date, day) && toSeconds(delivery.handed) < DEADLINE) {
            chosen.push_back(delivery);
        }
    }
    printFound(DELIVERIES_HEADERS, chosen, deliveryRow, "Таких доставок нет");
}

// Вариант 16
struct Rental {
    char code[24];
    char model[48];
    Date date;
    Time start;
    Time returned;
};

const vector<string> RENTALS_HEADERS{"Код", "Модель", "Дата", "Начало", "Возврат"};
const string SCOOTER_MODEL = "электросамокат";

Rental makeRental(const string& code, const string& model, Date date, Time start,
                  Time returned) {
    Rental rental = emptyRecord<Rental>();
    setText(rental.code, sizeof(rental.code), code);
    setText(rental.model, sizeof(rental.model), model);
    rental.date = date;
    rental.start = start;
    rental.returned = returned;
    return rental;
}

void readRental(Rental& rental) {
    rental = emptyRecord<Rental>();
    readTextField(RENTALS_HEADERS[0], rental.code, sizeof(rental.code));
    readTextField(RENTALS_HEADERS[1], rental.model, sizeof(rental.model));
    readDateField(RENTALS_HEADERS[2], rental.date);
    readTimeField(RENTALS_HEADERS[3], rental.start);
    readTimeField(RENTALS_HEADERS[4], rental.returned);
}

vector<string> rentalRow(const Rental& rental) {
    return {rental.code, rental.model, formatDate(rental.date), formatTime(rental.start),
            formatTime(rental.returned)};
}

vector<string> rideText(const Rental& rental) {
    int seconds = duration(rental.start, rental.returned);
    return {to_string(seconds / 3600) + " ч " + padded(seconds / 60 % 60, 2) + " мин"};
}

void task16() {
    vector<Rental> sample{
        makeRental("S-101", "Электросамокат", {9, 12, 2026}, {9, 10, 0}, {9, 55, 30}),
        makeRental("B-205", "Городской велосипед", {9, 12, 2026}, {10, 0, 0}, {12, 30, 0}),
        makeRental("S-102", "Электросамокат", {9, 12, 2026}, {13, 20, 0}, {14, 5, 0}),
        makeRental("S-101", "Электросамокат", {10, 12, 2026}, {18, 45, 0}, {20, 0, 0}),
        makeRental("B-207", "Горный велосипед", {10, 12, 2026}, {23, 30, 0}, {1, 15, 0})};
    vector<Rental> records;
    if (!prepare(16, "Аренда велосипедов и самокатов", sample, readRental, nullptr, records)) {
        return;
    }
    cout << "1) Аренды с продолжительностью поездки\n";
    printRecords(RENTALS_HEADERS, records, rentalRow, {"Поездка"}, rideText);
    cout << "\n2) Аренды модели «Электросамокат» с началом в интервал времени\n";
    int start, end;
    readTimeInterval(start, end);
    vector<Rental> chosen;
    for (const auto& rental : records) {
        int moment = toSeconds(rental.start);
        if (lowerText(rental.model) == SCOOTER_MODEL && moment >= start && moment <= end) {
            chosen.push_back(rental);
        }
    }
    printFound(RENTALS_HEADERS, chosen, rentalRow, "Таких аренд нет");
}

// Вариант 17
struct Meeting {
    char room[48];
    Date date;
    Time start;
    Time end;
    char responsible[64];
};

const vector<string> MEETINGS_HEADERS{"Переговорная", "Дата", "Начало", "Окончание",
                                      "Ответственный"};
const int AFTERNOON = 15 * 3600;

Meeting makeMeeting(const string& room, Date date, Time start, Time end,
                    const string& responsible) {
    Meeting meeting = emptyRecord<Meeting>();
    setText(meeting.room, sizeof(meeting.room), room);
    meeting.date = date;
    meeting.start = start;
    meeting.end = end;
    setText(meeting.responsible, sizeof(meeting.responsible), responsible);
    return meeting;
}

void readMeeting(Meeting& meeting) {
    meeting = emptyRecord<Meeting>();
    readTextField(MEETINGS_HEADERS[0], meeting.room, sizeof(meeting.room));
    readDateField(MEETINGS_HEADERS[1], meeting.date);
    readTimeField(MEETINGS_HEADERS[2], meeting.start);
    readTimeField(MEETINGS_HEADERS[3], meeting.end);
    readTextField(MEETINGS_HEADERS[4], meeting.responsible, sizeof(meeting.responsible));
}

string checkMeeting(const Meeting& meeting) {
    return endAfterStart(meeting.start, meeting.end);
}

vector<string> meetingRow(const Meeting& meeting) {
    return {meeting.room, formatDate(meeting.date), formatTime(meeting.start),
            formatTime(meeting.end), meeting.responsible};
}

vector<string> meetingMinutes(const Meeting& meeting) {
    return {minutesText(toSeconds(meeting.end) - toSeconds(meeting.start))};
}

vector<string> meetingWeekday(const Meeting& meeting) {
    return {weekdayText(meeting.date)};
}

void task17() {
    vector<Meeting> sample{
        makeMeeting("Байкал", {10, 12, 2026}, {15, 30, 0}, {16, 45, 0}, "Иванов И. И."),
        makeMeeting("Ладога", {11, 12, 2026}, {10, 0, 0}, {11, 0, 0}, "Петрова А. С."),
        makeMeeting("Байкал", {12, 12, 2026}, {16, 0, 0}, {17, 0, 0}, "Сидоров О. И."),
        makeMeeting("Онега", {14, 12, 2026}, {15, 0, 0}, {15, 40, 20}, "Кузнецова М. И."),
        makeMeeting("Ладога", {15, 12, 2026}, {17, 15, 0}, {18, 0, 0}, "Смирнов П. А.")};
    vector<Meeting> records;
    if (!prepare(17, "Бронирование переговорных", sample, readMeeting, checkMeeting, records)) {
        return;
    }
    cout << "1) Встречи с длительностью бронирования в минутах\n";
    printRecords(MEETINGS_HEADERS, records, meetingRow, {"Минут"}, meetingMinutes);
    cout << "\n2) Встречи в рабочие дни (пн–пт) с началом после 15:00\n";
    vector<Meeting> chosen;
    for (const auto& meeting : records) {
        if (weekday(meeting.date) <= 5 && toSeconds(meeting.start) > AFTERNOON) {
            chosen.push_back(meeting);
        }
    }
    printFound(MEETINGS_HEADERS, chosen, meetingRow, "Таких встреч нет", {"День недели"},
               meetingWeekday);
}

// Вариант 18
struct Trip {
    char plate[24];
    char driver[64];
    Date departure;
    Date arrival;
    double weight;
};

const vector<string> TRIPS_HEADERS{"Госномер", "Водитель", "Отправление", "Прибытие",
                                   "Груз, т"};
const int HEAVY_LOAD = 10;

Trip makeTrip(const string& plate, const string& driver, Date departure, Date arrival,
              double weight) {
    Trip trip = emptyRecord<Trip>();
    setText(trip.plate, sizeof(trip.plate), plate);
    setText(trip.driver, sizeof(trip.driver), driver);
    trip.departure = departure;
    trip.arrival = arrival;
    trip.weight = weight;
    return trip;
}

void readTrip(Trip& trip) {
    trip = emptyRecord<Trip>();
    readTextField(TRIPS_HEADERS[0], trip.plate, sizeof(trip.plate));
    readTextField(TRIPS_HEADERS[1], trip.driver, sizeof(trip.driver));
    readDateField(TRIPS_HEADERS[2], trip.departure);
    readDateField(TRIPS_HEADERS[3], trip.arrival);
    readRealField(TRIPS_HEADERS[4], 0, 100, trip.weight);
}

string checkTrip(const Trip& trip) {
    return dayNumber(trip.arrival) >= dayNumber(trip.departure)
               ? ""
               : "дата прибытия раньше даты отправления";
}

vector<string> tripRow(const Trip& trip) {
    return {trip.plate, trip.driver, formatDate(trip.departure), formatDate(trip.arrival),
            fixedText(trip.weight, 1)};
}

vector<string> tripDays(const Trip& trip) {
    return {to_string(daysBetween(trip.departure, trip.arrival))};
}

void task18() {
    vector<Trip> sample{makeTrip("А123ВС 78", "Орлов С. В.", {1, 12, 2026}, {3, 12, 2026}, 18.5),
                        makeTrip("К456МН 47", "Зайцев М. А.", {1, 12, 2026}, {1, 12, 2026}, 6.0),
                        makeTrip("Е789ОР 78", "Лебедев Д. И.", {1, 12, 2026}, {7, 12, 2026}, 10.0),
                        makeTrip("Т321УХ 98", "Никитин П. П.", {2, 12, 2026}, {4, 12, 2026}, 12.3),
                        makeTrip("В654СЕ 78", "Орлов С. В.", {1, 12, 2026}, {2, 12, 2026}, 10.5)};
    vector<Trip> records;
    if (!prepare(18, "Рейсы грузового транспорта", sample, readTrip, checkTrip, records)) {
        return;
    }
    cout << "1) Рейсы с длительностью в сутках\n";
    printRecords(TRIPS_HEADERS, records, tripRow, {"Суток"}, tripDays);
    cout << "\n2) Рейсы в указанную дату с грузом больше " << HEAVY_LOAD << " т\n";
    Date day = readDate();
    vector<Trip> chosen;
    for (const auto& trip : records) {
        if (sameDate(trip.departure, day) && trip.weight > HEAVY_LOAD) {
            chosen.push_back(trip);
        }
    }
    printFound(TRIPS_HEADERS, chosen, tripRow, "Таких рейсов нет");
}

// Вариант 19
struct Training {
    char section[48];
    char coach[64];
    Date date;
    Time start;
    int minutes;
};

const vector<string> TRAININGS_HEADERS{"Секция", "Тренер", "Дата", "Начало",
                                       "Длительность, мин"};
const int EVENING_START = 18 * 3600;
const int EVENING_END = 21 * 3600 + 30 * 60;

Training makeTraining(const string& section, const string& coach, Date date, Time start,
                      int minutes) {
    Training training = emptyRecord<Training>();
    setText(training.section, sizeof(training.section), section);
    setText(training.coach, sizeof(training.coach), coach);
    training.date = date;
    training.start = start;
    training.minutes = minutes;
    return training;
}

void readTraining(Training& training) {
    training = emptyRecord<Training>();
    readTextField(TRAININGS_HEADERS[0], training.section, sizeof(training.section));
    readTextField(TRAININGS_HEADERS[1], training.coach, sizeof(training.coach));
    readDateField(TRAININGS_HEADERS[2], training.date);
    readTimeField(TRAININGS_HEADERS[3], training.start);
    readIntField(TRAININGS_HEADERS[4], 1, 600, training.minutes);
}

vector<string> trainingRow(const Training& training) {
    return {training.section, training.coach, formatDate(training.date),
            formatTime(training.start), to_string(training.minutes)};
}

vector<string> trainingWeekdayAndEnd(const Training& training) {
    return {weekdayText(training.date), endTimeText(training.start, training.minutes * 60)};
}

void task19() {
    vector<Training> sample{
        makeTraining("Плавание", "Морозов А. А.", {14, 12, 2026}, {18, 0, 0}, 60),
        makeTraining("Бокс", "Соколов И. В.", {15, 12, 2026}, {19, 30, 0}, 90),
        makeTraining("Йога", "Волкова Е. С.", {16, 12, 2026}, {9, 0, 0}, 75),
        makeTraining("Футбол", "Ковалёв Д. Н.", {17, 12, 2026}, {21, 45, 0}, 120),
        makeTraining("Теннис", "Павлова М. О.", {18, 12, 2026}, {21, 30, 0}, 60)};
    vector<Training> records;
    if (!prepare(19, "Расписание спортивного клуба", sample, readTraining, nullptr, records)) {
        return;
    }
    cout << "1) Занятия с днём недели и временем окончания\n";
    printRecords(TRAININGS_HEADERS, records, trainingRow, {"День недели", "Окончание"},
                 trainingWeekdayAndEnd);
    cout << "\n2) Вечерние тренировки (начало с 18:00 до 21:30)\n";
    vector<Training> chosen;
    for (const auto& training : records) {
        int start = toSeconds(training.start);
        if (start >= EVENING_START && start <= EVENING_END) {
            chosen.push_back(training);
        }
    }
    printFound(TRAININGS_HEADERS, chosen, trainingRow, "Вечерних тренировок нет");
}

// Вариант 20
struct Call {
    char phone[32];
    char operatorName[64];
    Date date;
    Time start;
    int seconds;
};

const vector<string> CALLS_HEADERS{"Телефон", "Оператор", "Дата", "Начало", "Длительность, с"};

Call makeCall(const string& phone, const string& operatorName, Date date, Time start,
              int seconds) {
    Call call = emptyRecord<Call>();
    setText(call.phone, sizeof(call.phone), phone);
    setText(call.operatorName, sizeof(call.operatorName), operatorName);
    call.date = date;
    call.start = start;
    call.seconds = seconds;
    return call;
}

void readCall(Call& call) {
    call = emptyRecord<Call>();
    readTextField(CALLS_HEADERS[0], call.phone, sizeof(call.phone));
    readTextField(CALLS_HEADERS[1], call.operatorName, sizeof(call.operatorName));
    readDateField(CALLS_HEADERS[2], call.date);
    readTimeField(CALLS_HEADERS[3], call.start);
    readIntField(CALLS_HEADERS[4], 0, DAY_SECONDS - 1, call.seconds);
}

string checkCall(const Call& call) {
    return notInFuture(call.date);
}

vector<string> callRow(const Call& call) {
    return {call.phone, call.operatorName, formatDate(call.date), formatTime(call.start),
            to_string(call.seconds)};
}

vector<string> callEndAndAge(const Call& call) {
    return {endTimeText(call.start, call.seconds), to_string(daysBetween(call.date, TODAY))};
}

void task20() {
    vector<Call> sample{makeCall("+79110000001", "Андреева Ю.", daysAgo(1), {10, 0, 0}, 185),
                        makeCall("+79210000002", "Белов К.", daysAgo(1), {10, 20, 30}, 600),
                        makeCall("+79310000003", "Андреева Ю.", daysAgo(4), {23, 58, 0}, 300),
                        makeCall("+79010000004", "Белов К.", daysAgo(1), {15, 45, 0}, 42),
                        makeCall("+79510000005", "Андреева Ю.", daysAgo(0), {9, 5, 0}, 1250)};
    vector<Call> records;
    if (!prepare(20, "Звонки колл-центра", sample, readCall, checkCall, records)) {
        return;
    }
    cout << "1) Звонки со временем окончания и давностью на " << formatDate(TODAY) << '\n';
    printRecords(CALLS_HEADERS, records, callRow, {"Окончание", "Прошло дней"}, callEndAndAge);
    cout << "\n2) Звонки в указанную дату и интервал времени\n";
    Date day = readDate();
    int start, end;
    readTimeInterval(start, end);
    vector<Call> chosen;
    for (const auto& call : records) {
        int moment = toSeconds(call.start);
        if (sameDate(call.date, day) && moment >= start && moment <= end) {
            chosen.push_back(call);
        }
    }
    printFound(CALLS_HEADERS, chosen, callRow, "В этот интервал звонков не было");
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    while (true) {
        cout << "\n==================================================\n";
        cout << " 1. Сеансы радиоэфира\n";
        cout << " 2. Сотрудники предприятия\n";
        cout << " 3. Биллинг интернет-провайдера\n";
        cout << " 4. Городское строительство\n";
        cout << " 5. Счётчик посещений сайта\n";
        cout << " 6. Продуктовый магазин\n";
        cout << " 7. Расписание сессии\n";
        cout << " 8. Расписание поездов\n";
        cout << " 9. Журнал событий Windows\n";
        cout << "10. Учёт посещения работы\n";
        cout << "11. Афиша кинотеатра\n";
        cout << "12. Статистика почтового сервера\n";
        cout << "13. Профилактика на телестудии\n";
        cout << "14. Список группы студентов\n";
        cout << "15. Курьерская служба\n";
        cout << "16. Аренда велосипедов и самокатов\n";
        cout << "17. Бронирование переговорных\n";
        cout << "18. Рейсы грузового транспорта\n";
        cout << "19. Расписание спортивного клуба\n";
        cout << "20. Звонки колл-центра\n";
        cout << " 0. Выход\n";
        cout << "==================================================\n";

        string choice = readText("Номер варианта -> ");
        if (choice == "0") {
            break;
        }

        cout << "\n";
        if (choice == "1") {
            task01();
        } else if (choice == "2") {
            task02();
        } else if (choice == "3") {
            task03();
        } else if (choice == "4") {
            task04();
        } else if (choice == "5") {
            task05();
        } else if (choice == "6") {
            task06();
        } else if (choice == "7") {
            task07();
        } else if (choice == "8") {
            task08();
        } else if (choice == "9") {
            task09();
        } else if (choice == "10") {
            task10();
        } else if (choice == "11") {
            task11();
        } else if (choice == "12") {
            task12();
        } else if (choice == "13") {
            task13();
        } else if (choice == "14") {
            task14();
        } else if (choice == "15") {
            task15();
        } else if (choice == "16") {
            task16();
        } else if (choice == "17") {
            task17();
        } else if (choice == "18") {
            task18();
        } else if (choice == "19") {
            task19();
        } else if (choice == "20") {
            task20();
        } else {
            cout << "Нет такого варианта\n";
        }
    }

    return 0;
}
