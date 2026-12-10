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

// Полных лет на дату day
int ageOn(const Date& birth, const Date& day) {
    bool beforeBirthday = day.month < birth.month ||
                          (day.month == birth.month && day.day < birth.day);
    return day.year - birth.year - (beforeBirthday ? 1 : 0);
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

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task02();
    return 0;
}
