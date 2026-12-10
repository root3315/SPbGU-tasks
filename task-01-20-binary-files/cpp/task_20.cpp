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

// Дата и время хранятся числами: так структуру можно записать в файл одним блоком байт
struct Date {
    int day;
    int month;
    int year;
};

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

int daysInMonth(int year, int month) {
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return (month == 2 && leap) ? 29 : days[month - 1];
}

bool parseDate(const string& text, Date& date) {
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

// Есть ли в тексте все слова (без учёта регистра)
bool containsWords(const string& text, const vector<string>& words) {
    istringstream stream(lowerText(text));
    vector<string> parts;
    string part;
    while (stream >> part) {
        parts.push_back(part);
    }
    for (const auto& word : words) {
        if (find(parts.begin(), parts.end(), word) == parts.end()) {
            return false;
        }
    }
    return true;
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

void readDateField(const string& label, Date& date) {
    while (!parseDate(readText(fieldPrompt(label)), date)) {
        cout << "Ошибка: нужна дата в виде ДД.ММ.ГГГГ, год от 1900 до 2100\n";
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

void printCard(const vector<string>& headers, const vector<string>& row) {
    for (size_t i = 0; i < headers.size(); ++i) {
        cout << "  " << headers[i] << ": " << row[i] << '\n';
    }
}

template <typename T>
vector<vector<string>> toRows(const vector<T>& records, vector<string> (*toRow)(const T&)) {
    vector<vector<string>> rows;
    for (const auto& record : records) {
        rows.push_back(toRow(record));
    }
    return rows;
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

// Создаёт бинарный файл варианта (пример или ввод с клавиатуры) и читает записи из него
template <typename T>
bool prepare(int variant, const string& title, const vector<string>& headers,
             const vector<T>& sample, void (*readRecord)(T&),
             vector<string> (*toRow)(const T&), vector<T>& records) {
    printTitle("Вариант " + to_string(variant) + ". " + title);
    int count = readInt("Сколько записей ввести (0 — записать пример): ", 0, MAX_RECORDS);
    records = sample;
    if (count > 0) {
        records.assign(count, T{});
        for (int i = 0; i < count; ++i) {
            cout << "Запись " << i + 1 << '\n';
            readRecord(records[i]);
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
    printTable(headers, toRows(records, toRow));
    cout << '\n';
    return true;
}

// Новая запись с нулями во всех байтах, включая выравнивание: в файл не попадёт мусор
template <typename T>
T emptyRecord() {
    T record;
    memset(&record, 0, sizeof(T));
    return record;
}

// Вариант 20
struct Athlete {
    char surname[32];
    char sport[32];
    int age;
    double result;
    Date competitionDate;
};

const vector<string> ATHLETES_HEADERS{"Фамилия", "Вид спорта", "Возраст", "Результат",
                                      "Дата соревнования"};

Athlete makeAthlete(const string& surname, const string& sport, int age, double result,
                    Date competitionDate) {
    Athlete athlete = emptyRecord<Athlete>();
    setText(athlete.surname, sizeof(athlete.surname), surname);
    setText(athlete.sport, sizeof(athlete.sport), sport);
    athlete.age = age;
    athlete.result = result;
    athlete.competitionDate = competitionDate;
    return athlete;
}

void readAthlete(Athlete& athlete) {
    athlete = emptyRecord<Athlete>();
    readTextField(ATHLETES_HEADERS[0], athlete.surname, sizeof(athlete.surname));
    readTextField(ATHLETES_HEADERS[1], athlete.sport, sizeof(athlete.sport));
    readIntField(ATHLETES_HEADERS[2], 5, 100, athlete.age);
    readRealField(ATHLETES_HEADERS[3], 0, 100000, athlete.result);
    readDateField(ATHLETES_HEADERS[4], athlete.competitionDate);
}

vector<string> athleteRow(const Athlete& athlete) {
    return {athlete.surname, athlete.sport, to_string(athlete.age), fixedText(athlete.result),
            formatDate(athlete.competitionDate)};
}

void task20() {
    vector<Athlete> sample{makeAthlete("Иванов", "бег 100 м", 21, 10.52, {12, 6, 2026}),
                           makeAthlete("Петров", "бег 100 м", 24, 10.31, {12, 6, 2026}),
                           makeAthlete("Сидоров", "прыжки в длину", 20, 7.85, {13, 6, 2026}),
                           makeAthlete("Кузнецов", "бег 100 м", 22, 10.47, {2, 7, 2026}),
                           makeAthlete("Волков", "бег 200 м", 19, 21.3, {2, 7, 2026}),
                           makeAthlete("Морозов", "бег 100 м", 18, 10.9, {2, 7, 2026})};
    vector<Athlete> records;
    if (!prepare(20, "Лучший бегун на 100 м младше 23 лет", ATHLETES_HEADERS, sample, readAthlete,
                 athleteRow, records)) {
        return;
    }
    const Athlete* best = nullptr;
    for (const auto& athlete : records) {
        if (containsWords(athlete.sport, {"бег", "100"}) && athlete.age < 23 &&
            (best == nullptr || athlete.result < best->result)) {
            best = &athlete;
        }
    }
    if (best == nullptr) {
        cout << "Бегунов на 100 м младше 23 лет нет\n";
        return;
    }
    cout << "Лучший результат в беге на 100 м среди спортсменов младше 23 лет:\n";
    printCard(ATHLETES_HEADERS, athleteRow(*best));
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task20();
    return 0;
}
