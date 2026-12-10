#include <algorithm>
#include <cstdlib>
#include <cstring>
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

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task03();
    return 0;
}
