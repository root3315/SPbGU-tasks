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

// Дата и время хранятся числами: так структуру можно записать в файл одним блоком байт
struct Date {
    int day;
    int month;
    int year;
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

int daysBetween(const Date& from, const Date& to) {
    return dayNumber(to) - dayNumber(from);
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

string padded(int value, int width) {
    ostringstream out;
    out << setfill('0') << setw(width) << value;
    return out.str();
}

string formatDate(const Date& date) {
    return padded(date.day, 2) + '.' + padded(date.month, 2) + '.' + padded(date.year, 4);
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

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task04();
    return 0;
}
