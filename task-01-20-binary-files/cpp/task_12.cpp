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

// Вариант 12
struct Employee {
    char surname[32];
    char position[32];
    double salary;
    Date birthDate;
};

const vector<string> EMPLOYEES_HEADERS{"Фамилия", "Должность", "Зарплата, руб.",
                                       "Дата рождения"};

Employee makeEmployee(const string& surname, const string& position, double salary,
                      Date birthDate) {
    Employee employee = emptyRecord<Employee>();
    setText(employee.surname, sizeof(employee.surname), surname);
    setText(employee.position, sizeof(employee.position), position);
    employee.salary = salary;
    employee.birthDate = birthDate;
    return employee;
}

void readEmployee(Employee& employee) {
    employee = emptyRecord<Employee>();
    readTextField(EMPLOYEES_HEADERS[0], employee.surname, sizeof(employee.surname));
    readTextField(EMPLOYEES_HEADERS[1], employee.position, sizeof(employee.position));
    readRealField(EMPLOYEES_HEADERS[2], 0, 10000000, employee.salary);
    readDateField(EMPLOYEES_HEADERS[3], employee.birthDate);
}

vector<string> employeeRow(const Employee& employee) {
    return {employee.surname, employee.position, fixedText(employee.salary),
            formatDate(employee.birthDate)};
}

// Полных лет на дату day
int ageOn(const Date& birth, const Date& day) {
    bool beforeBirthday =
        day.month < birth.month || (day.month == birth.month && day.day < birth.day);
    return day.year - birth.year - (beforeBirthday ? 1 : 0);
}

void task12() {
    vector<Employee> sample{makeEmployee("Иванов", "менеджер", 80000.0, {15, 5, 1998}),
                            makeEmployee("Петров", "программист", 150000.0, {10, 10, 2000}),
                            makeEmployee("Сидоров", "аналитик", 120000.0, {1, 1, 1990}),
                            makeEmployee("Козлова", "дизайнер", 95000.0, {20, 12, 1999}),
                            makeEmployee("Морозов", "стажёр", 40000.0, {1, 9, 2004}),
                            makeEmployee("Белова", "тестировщик", 110000.0, {3, 3, 2001})};
    vector<Employee> records;
    if (!prepare(12, "Молодые сотрудники с зарплатой выше средней", EMPLOYEES_HEADERS, sample,
                 readEmployee, employeeRow, records)) {
        return;
    }
    double total = 0;
    for (const auto& employee : records) {
        total += employee.salary;
    }
    double average = total / records.size();
    Date now = today();
    vector<Employee> chosen;
    for (const auto& employee : records) {
        if (employee.salary > average && ageOn(employee.birthDate, now) < 30) {
            chosen.push_back(employee);
        }
    }
    cout << "Средняя зарплата: " << fixedText(average) << " руб.\n";
    cout << "Сотрудники моложе 30 лет с зарплатой выше средней:\n";
    if (chosen.empty()) {
        cout << "  таких сотрудников нет\n";
    } else {
        printTable(EMPLOYEES_HEADERS, toRows(chosen, employeeRow));
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task12();
    return 0;
}
