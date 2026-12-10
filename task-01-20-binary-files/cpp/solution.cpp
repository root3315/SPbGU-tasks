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

struct Time {
    int hours;
    int minutes;
};

Date today() {
    time_t current = time(nullptr);
    tm local = *localtime(&current);
    return {local.tm_mday, local.tm_mon + 1, local.tm_year + 1900};
}

const int THIS_YEAR = today().year;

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

bool parseTime(const string& text, Time& value) {
    vector<int> parts;
    if (!parseParts(text, ':', 2, parts) || parts[0] > 23 || parts[1] > 59) {
        return false;
    }
    value = {parts[0], parts[1]};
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

bool containsText(const string& text, const string& part) {
    return lowerText(text).find(part) != string::npos;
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
    while (!parseDate(readText(fieldPrompt(label)), date)) {
        cout << "Ошибка: нужна дата в виде ДД.ММ.ГГГГ, год от 1900 до 2100\n";
    }
}

void readTimeField(const string& label, Time& value) {
    while (!parseTime(readText(fieldPrompt(label)), value)) {
        cout << "Ошибка: нужно время в виде ЧЧ:ММ\n";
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

string formatTime(const Time& value) {
    return padded(value.hours, 2) + ':' + padded(value.minutes, 2);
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

// Вариант 1
struct Goods {
    char name[48];
    double price;
    int count;
};

const vector<string> GOODS_HEADERS{"Наименование", "Цена, руб.", "Количество"};

Goods makeGoods(const string& name, double price, int count) {
    Goods goods = emptyRecord<Goods>();
    setText(goods.name, sizeof(goods.name), name);
    goods.price = price;
    goods.count = count;
    return goods;
}

void readGoods(Goods& goods) {
    goods = emptyRecord<Goods>();
    readTextField(GOODS_HEADERS[0], goods.name, sizeof(goods.name));
    readRealField(GOODS_HEADERS[1], 0, 10000000, goods.price);
    readIntField(GOODS_HEADERS[2], 0, 1000000, goods.count);
}

vector<string> goodsRow(const Goods& goods) {
    return {goods.name, fixedText(goods.price), to_string(goods.count)};
}

void task01() {
    vector<Goods> sample{makeGoods("Хлеб", 45.5, 120), makeGoods("Молоко", 89.9, 80),
                         makeGoods("Сыр", 650.0, 15), makeGoods("Яблоки", 129.99, 40),
                         makeGoods("Чай", 210.0, 0)};
    vector<Goods> records;
    if (!prepare(1, "Стоимость товаров", GOODS_HEADERS, sample, readGoods, goodsRow, records)) {
        return;
    }
    double total = 0, prices = 0;
    long long quantity = 0;
    for (const auto& goods : records) {
        total += goods.price * goods.count;
        prices += goods.price;
        quantity += goods.count;
    }
    cout << "Общая стоимость товара: " << fixedText(total) << " руб.\n";
    cout << "Средняя цена по позициям: " << fixedText(prices / records.size()) << " руб.\n";
    if (quantity > 0) {
        cout << "Средняя цена единицы товара: " << fixedText(total / quantity) << " руб.\n";
    } else {
        cout << "Товара в наличии нет\n";
    }
}

// Вариант 2
struct StockItem {
    char name[48];
    double price;
    char unit[24];
};

const vector<string> STOCK_HEADERS{"Наименование", "Цена, руб.", "Ед. изм."};

StockItem makeStockItem(const string& name, double price, const string& unit) {
    StockItem item = emptyRecord<StockItem>();
    setText(item.name, sizeof(item.name), name);
    item.price = price;
    setText(item.unit, sizeof(item.unit), unit);
    return item;
}

void readStockItem(StockItem& item) {
    item = emptyRecord<StockItem>();
    readTextField(STOCK_HEADERS[0], item.name, sizeof(item.name));
    readRealField(STOCK_HEADERS[1], 0, 10000000, item.price);
    readTextField(STOCK_HEADERS[2], item.unit, sizeof(item.unit));
}

vector<string> stockRow(const StockItem& item) {
    return {item.name, fixedText(item.price), item.unit};
}

void task02() {
    vector<StockItem> sample{
        makeStockItem("Цемент", 520.0, "мешок"), makeStockItem("Кирпич", 18.5, "шт"),
        makeStockItem("Краска", 1450.0, "банка"), makeStockItem("Ламинат", 1450.0, "упаковка"),
        makeStockItem("Гвозди", 320.0, "кг")};
    vector<StockItem> records;
    if (!prepare(2, "Самый дорогой товар", STOCK_HEADERS, sample, readStockItem, stockRow,
                 records)) {
        return;
    }
    double top = records[0].price;
    for (const auto& item : records) {
        top = max(top, item.price);
    }
    vector<StockItem> chosen;
    for (const auto& item : records) {
        if (item.price == top) {
            chosen.push_back(item);
        }
    }
    cout << "Самый дорогой товар на складе:\n";
    printTable(STOCK_HEADERS, toRows(chosen, stockRow));
}

// Вариант 3
struct Worker {
    char name[48];
    char position[48];
    double salary;
};

const vector<string> WORKERS_HEADERS{"Работник", "Должность", "Зарплата, руб."};

Worker makeWorker(const string& name, const string& position, double salary) {
    Worker worker = emptyRecord<Worker>();
    setText(worker.name, sizeof(worker.name), name);
    setText(worker.position, sizeof(worker.position), position);
    worker.salary = salary;
    return worker;
}

void readWorker(Worker& worker) {
    worker = emptyRecord<Worker>();
    readTextField(WORKERS_HEADERS[0], worker.name, sizeof(worker.name));
    readTextField(WORKERS_HEADERS[1], worker.position, sizeof(worker.position));
    readRealField(WORKERS_HEADERS[2], 0, 10000000, worker.salary);
}

vector<string> workerRow(const Worker& worker) {
    return {worker.name, worker.position, fixedText(worker.salary)};
}

void task03() {
    vector<Worker> sample{makeWorker("Иванов И. И.", "слесарь", 65000.0),
                          makeWorker("Петров П. П.", "токарь", 70000.0),
                          makeWorker("Сидоров С. С.", "Слесарь-ремонтник", 72000.0),
                          makeWorker("Кузнецов К. К.", "инженер", 90000.0),
                          makeWorker("Смирнов А. А.", "слесарь", 58000.0)};
    vector<Worker> records;
    if (!prepare(3, "Зарплата слесарей", WORKERS_HEADERS, sample, readWorker, workerRow,
                 records)) {
        return;
    }
    double total = 0;
    int count = 0;
    for (const auto& worker : records) {
        if (containsText(worker.position, "слесарь")) {
            total += worker.salary;
            ++count;
        }
    }
    if (count == 0) {
        cout << "Слесарей на заводе нет\n";
        return;
    }
    cout << "Слесарей: " << count << '\n';
    cout << "Средняя зарплата слесарей: " << fixedText(total / count) << " руб.\n";
}

// Варианты 4 и 5
struct Screen {
    char firm[32];
    double diagonal;
    double price;
};

const vector<string> SCREENS_HEADERS{"Фирма", "Диагональ, дюйм", "Цена, руб."};

Screen makeScreen(const string& firm, double diagonal, double price) {
    Screen screen = emptyRecord<Screen>();
    setText(screen.firm, sizeof(screen.firm), firm);
    screen.diagonal = diagonal;
    screen.price = price;
    return screen;
}

void readScreen(Screen& screen) {
    screen = emptyRecord<Screen>();
    readTextField(SCREENS_HEADERS[0], screen.firm, sizeof(screen.firm));
    readRealField(SCREENS_HEADERS[1], 1, 200, screen.diagonal);
    readRealField(SCREENS_HEADERS[2], 0, 10000000, screen.price);
}

vector<string> screenRow(const Screen& screen) {
    return {screen.firm, fixedText(screen.diagonal, 1), fixedText(screen.price)};
}

void task04() {
    vector<Screen> sample{makeScreen("LG", 24.0, 15990.0), makeScreen("Samsung", 18.5, 9990.0),
                          makeScreen("Dell", 27.0, 28990.0), makeScreen("AOC", 19.0, 11490.0),
                          makeScreen("Acer", 21.5, 12990.0)};
    vector<Screen> records;
    if (!prepare(4, "Мониторы от 19 дюймов", SCREENS_HEADERS, sample, readScreen, screenRow,
                 records)) {
        return;
    }
    vector<Screen> large;
    double total = 0;
    for (const auto& screen : records) {
        if (screen.diagonal >= 19) {
            large.push_back(screen);
            total += screen.price;
        }
    }
    if (large.empty()) {
        cout << "Мониторов от 19 дюймов нет\n";
        return;
    }
    cout << "Мониторы от 19 дюймов:\n";
    printTable(SCREENS_HEADERS, toRows(large, screenRow));
    cout << "\nСредняя цена: " << fixedText(total / large.size()) << " руб.\n";
}

void task05() {
    vector<Screen> sample{makeScreen("Samsung", 43.0, 35990.0), makeScreen("Samsung", 32.0, 21990.0),
                          makeScreen("LG", 50.0, 45990.0), makeScreen("SAMSUNG", 55.0, 59990.0),
                          makeScreen("Xiaomi", 43.0, 27990.0), makeScreen("samsung", 65.0, 89990.0)};
    vector<Screen> records;
    if (!prepare(5, "Телевизоры Samsung больше 32 дюймов", SCREENS_HEADERS, sample, readScreen,
                 screenRow, records)) {
        return;
    }
    vector<Screen> chosen;
    for (const auto& screen : records) {
        if (lowerText(screen.firm) == "samsung" && screen.diagonal > 32) {
            chosen.push_back(screen);
        }
    }
    cout << "Телевизоров Samsung больше 32 дюймов: " << chosen.size() << '\n';
    if (!chosen.empty()) {
        printTable(SCREENS_HEADERS, toRows(chosen, screenRow));
    }
}

// Вариант 6
struct FullComputer {
    char name[40];
    double frequency;
    int memory;
    int disk;
    char monitorType[24];
    double monitorSize;
    double price;
};

const vector<string> FULL_COMPUTERS_HEADERS{"Компьютер", "Процессор, ГГц", "ОЗУ, ГБ", "Диск, ГБ",
                                            "Тип монитора", "Монитор, дюйм", "Цена, руб."};

FullComputer makeFullComputer(const string& name, double frequency, int memory, int disk,
                              const string& monitorType, double monitorSize, double price) {
    FullComputer computer = emptyRecord<FullComputer>();
    setText(computer.name, sizeof(computer.name), name);
    computer.frequency = frequency;
    computer.memory = memory;
    computer.disk = disk;
    setText(computer.monitorType, sizeof(computer.monitorType), monitorType);
    computer.monitorSize = monitorSize;
    computer.price = price;
    return computer;
}

void readFullComputer(FullComputer& computer) {
    computer = emptyRecord<FullComputer>();
    readTextField(FULL_COMPUTERS_HEADERS[0], computer.name, sizeof(computer.name));
    readRealField(FULL_COMPUTERS_HEADERS[1], 0, 10, computer.frequency);
    readIntField(FULL_COMPUTERS_HEADERS[2], 1, 4096, computer.memory);
    readIntField(FULL_COMPUTERS_HEADERS[3], 1, 100000, computer.disk);
    readTextField(FULL_COMPUTERS_HEADERS[4], computer.monitorType, sizeof(computer.monitorType));
    readRealField(FULL_COMPUTERS_HEADERS[5], 1, 100, computer.monitorSize);
    readRealField(FULL_COMPUTERS_HEADERS[6], 0, 10000000, computer.price);
}

vector<string> fullComputerRow(const FullComputer& computer) {
    return {computer.name,          fixedText(computer.frequency, 1),
            to_string(computer.memory), to_string(computer.disk),
            computer.monitorType,   fixedText(computer.monitorSize, 1),
            fixedText(computer.price)};
}

void task06() {
    vector<FullComputer> sample{
        makeFullComputer("HP Pavilion", 3.6, 8, 512, "IPS", 23.8, 64990.0),
        makeFullComputer("Lenovo IdeaCentre", 3.9, 16, 1000, "VA", 27.0, 89990.0),
        makeFullComputer("Acer Aspire", 4.5, 4, 500, "TN", 21.5, 45990.0),
        makeFullComputer("Old Office", 4.8, 1, 250, "TN", 19.0, 15000.0)};
    vector<FullComputer> records;
    if (!prepare(6, "Самый производительный компьютер", FULL_COMPUTERS_HEADERS, sample,
                 readFullComputer, fullComputerRow, records)) {
        return;
    }
    const FullComputer* best = nullptr;
    for (const auto& computer : records) {
        // при равенстве частоты остаётся первый в файле
        if (computer.memory >= 2 && (best == nullptr || computer.frequency > best->frequency)) {
            best = &computer;
        }
    }
    if (best == nullptr) {
        cout << "Компьютеров с ОЗУ от 2 ГБ нет\n";
        return;
    }
    cout << "Компьютер с наибольшей частотой процессора при ОЗУ от 2 ГБ:\n";
    printCard(FULL_COMPUTERS_HEADERS, fullComputerRow(*best));
}

// Вариант 7
struct Computer {
    char name[40];
    double frequency;
    int memory;
    int disk;
    double price;
};

const vector<string> COMPUTERS_HEADERS{"Компьютер", "Процессор, ГГц", "ОЗУ, ГБ", "Диск, ГБ",
                                       "Цена, руб."};

Computer makeComputer(const string& name, double frequency, int memory, int disk, double price) {
    Computer computer = emptyRecord<Computer>();
    setText(computer.name, sizeof(computer.name), name);
    computer.frequency = frequency;
    computer.memory = memory;
    computer.disk = disk;
    computer.price = price;
    return computer;
}

void readComputer(Computer& computer) {
    computer = emptyRecord<Computer>();
    readTextField(COMPUTERS_HEADERS[0], computer.name, sizeof(computer.name));
    readRealField(COMPUTERS_HEADERS[1], 0, 10, computer.frequency);
    readIntField(COMPUTERS_HEADERS[2], 1, 4096, computer.memory);
    readIntField(COMPUTERS_HEADERS[3], 1, 100000, computer.disk);
    readRealField(COMPUTERS_HEADERS[4], 0, 10000000, computer.price);
}

vector<string> computerRow(const Computer& computer) {
    return {computer.name, fixedText(computer.frequency, 1), to_string(computer.memory),
            to_string(computer.disk), fixedText(computer.price)};
}

void task07() {
    vector<Computer> sample{makeComputer("Asus ROG", 3.8, 16, 1000, 129990.0),
                            makeComputer("Asus VivoPC", 2.0, 4, 256, 29990.0),
                            makeComputer("HP Pavilion", 3.6, 8, 512, 64990.0),
                            makeComputer("ASUS ExpertCenter", 2.9, 8, 512, 54990.0),
                            makeComputer("Lenovo", 2.4, 8, 256, 39990.0)};
    vector<Computer> records;
    if (!prepare(7, "Компьютеры Asus быстрее 2 ГГц", COMPUTERS_HEADERS, sample, readComputer,
                 computerRow, records)) {
        return;
    }
    vector<Computer> chosen;
    double total = 0;
    for (const auto& computer : records) {
        if (containsWords(computer.name, {"asus"}) && computer.frequency > 2) {
            chosen.push_back(computer);
            total += computer.price;
        }
    }
    if (chosen.empty()) {
        cout << "Компьютеров Asus с частотой больше 2 ГГц нет\n";
        return;
    }
    cout << "Компьютеры Asus с частотой больше 2 ГГц:\n";
    printTable(COMPUTERS_HEADERS, toRows(chosen, computerRow));
    cout << "\nОбщая стоимость: " << fixedText(total) << " руб.\n";
}

// Вариант 8
struct Player {
    char surname[32];
    char role[32];
    int age;
    int games;
    Date gameDate;
    int goals;
};

const vector<string> PLAYERS_HEADERS{"Фамилия", "Амплуа", "Возраст", "Игр в сезоне", "Дата игры",
                                     "Голов"};
const vector<string> ROLES{"вратарь", "защитник", "полузащитник", "нападающий"};

Player makePlayer(const string& surname, const string& role, int age, int games, Date gameDate,
                  int goals) {
    Player player = emptyRecord<Player>();
    setText(player.surname, sizeof(player.surname), surname);
    setText(player.role, sizeof(player.role), role);
    player.age = age;
    player.games = games;
    player.gameDate = gameDate;
    player.goals = goals;
    return player;
}

void readPlayer(Player& player) {
    player = emptyRecord<Player>();
    readTextField(PLAYERS_HEADERS[0], player.surname, sizeof(player.surname));
    readChoiceField(PLAYERS_HEADERS[1], ROLES, player.role, sizeof(player.role));
    readIntField(PLAYERS_HEADERS[2], 14, 60, player.age);
    readIntField(PLAYERS_HEADERS[3], 0, 200, player.games);
    readDateField(PLAYERS_HEADERS[4], player.gameDate);
    readIntField(PLAYERS_HEADERS[5], 0, 50, player.goals);
}

vector<string> playerRow(const Player& player) {
    return {player.surname,          player.role,
            to_string(player.age),   to_string(player.games),
            formatDate(player.gameDate), to_string(player.goals)};
}

// Ключ для сравнения дат: ГГГГММДД
int dateKey(const Date& date) {
    return date.year * 10000 + date.month * 100 + date.day;
}

void task08() {
    vector<Player> sample{
        makePlayer("Смирнов", "нападающий", 27, 18, {1, 3, 2026}, 3),
        makePlayer("Смирнов", "нападающий", 27, 18, {8, 3, 2026}, 1),
        makePlayer("Смирнов", "нападающий", 27, 18, {15, 3, 2026}, 0),
        makePlayer("Смирнов", "нападающий", 27, 18, {22, 3, 2026}, 1),
        makePlayer("Смирнов", "нападающий", 27, 18, {29, 3, 2026}, 1),
        makePlayer("Смирнов", "нападающий", 27, 18, {5, 4, 2026}, 0),
        makePlayer("Козлов", "нападающий", 24, 15, {1, 3, 2026}, 0),
        makePlayer("Козлов", "нападающий", 24, 15, {8, 3, 2026}, 1),
        makePlayer("Козлов", "нападающий", 24, 15, {22, 3, 2026}, 2),
        makePlayer("Козлов", "нападающий", 24, 15, {5, 4, 2026}, 1),
        makePlayer("Попов", "полузащитник", 29, 20, {15, 3, 2026}, 3)};
    vector<Player> records;
    if (!prepare(8, "Лучший нападающий", PLAYERS_HEADERS, sample, readPlayer, playerRow,
                 records)) {
        return;
    }

    vector<Date> games;  // все даты игр без повторов, по возрастанию
    bool hasForwards = false;
    for (const auto& player : records) {
        hasForwards = hasForwards || string(player.role) == "нападающий";
        bool known = false;
        for (const auto& day : games) {
            known = known || dateKey(day) == dateKey(player.gameDate);
        }
        if (!known) {
            games.push_back(player.gameDate);
        }
    }
    if (!hasForwards) {
        cout << "Нападающих в файле нет\n";
        return;
    }
    sort(games.begin(), games.end(),
         [](const Date& first, const Date& second) { return dateKey(first) < dateKey(second); });
    if (games.size() > 5) {
        games.erase(games.begin(), games.end() - 5);
    }
    int firstKey = dateKey(games.front());

    cout << "Последние игры клуба: ";
    for (size_t i = 0; i < games.size(); ++i) {
        cout << (i > 0 ? ", " : "") << formatDate(games[i]);
    }
    cout << '\n';

    vector<string> names;  // нападающие в порядке появления в файле
    vector<int> goals;
    for (const auto& player : records) {
        if (string(player.role) != "нападающий") {
            continue;
        }
        size_t index = find(names.begin(), names.end(), player.surname) - names.begin();
        if (index == names.size()) {
            names.push_back(player.surname);
            goals.push_back(0);
        }
        if (dateKey(player.gameDate) >= firstKey) {
            goals[index] += player.goals;
        }
    }
    cout << "Голы нападающих за эти игры:\n";
    for (size_t i = 0; i < names.size(); ++i) {
        cout << "  " << names[i] << ": " << goals[i] << '\n';
    }
    int best = *max_element(goals.begin(), goals.end());
    string leaders;
    for (size_t i = 0; i < names.size(); ++i) {
        if (goals[i] == best) {
            leaders += (leaders.empty() ? "" : ", ") + names[i];
        }
    }
    cout << "Лучший нападающий: " << leaders << " (голов: " << best << ")\n";
}

// Вариант 9
struct Book {
    char author[40];
    char title[64];
    int copies;
    double price;
    int year;
};

const vector<string> BOOKS_HEADERS{"Автор", "Название", "Тираж", "Цена, руб.", "Год издания"};

Book makeBook(const string& author, const string& title, int copies, double price, int year) {
    Book book = emptyRecord<Book>();
    setText(book.author, sizeof(book.author), author);
    setText(book.title, sizeof(book.title), title);
    book.copies = copies;
    book.price = price;
    book.year = year;
    return book;
}

void readBook(Book& book) {
    book = emptyRecord<Book>();
    readTextField(BOOKS_HEADERS[0], book.author, sizeof(book.author));
    readTextField(BOOKS_HEADERS[1], book.title, sizeof(book.title));
    readIntField(BOOKS_HEADERS[2], 1, 100000000, book.copies);
    readRealField(BOOKS_HEADERS[3], 0, 1000000, book.price);
    readIntField(BOOKS_HEADERS[4], 1450, 2100, book.year);
}

vector<string> bookRow(const Book& book) {
    return {book.author, book.title, to_string(book.copies), fixedText(book.price),
            to_string(book.year)};
}

void task09() {
    vector<Book> sample{
        makeBook("Агата Кристи", "Убийство в Восточном экспрессе", 50000, 450.0, 2019),
        makeBook("Борис Акунин", "Азазель", 100000, 390.0, 2018),
        makeBook("Агата Кристи", "Убийство Роджера Экройда", 30000, 420.0, 2020),
        makeBook("Дарья Донцова", "Крутые наследнички", 80000, 250.0, 2021),
        makeBook("Иван Петров", "Тихое убийство", 5000, 300.0, 2023)};
    vector<Book> records;
    if (!prepare(9, "Книги со словом «Убийство»", BOOKS_HEADERS, sample, readBook, bookRow,
                 records)) {
        return;
    }
    vector<Book> chosen;
    vector<string> authors;
    for (const auto& book : records) {
        if (containsText(book.title, "убийство")) {
            chosen.push_back(book);
            if (find(authors.begin(), authors.end(), book.author) == authors.end()) {
                authors.push_back(book.author);
            }
        }
    }
    if (chosen.empty()) {
        cout << "Книг со словом «Убийство» в названии нет\n";
        return;
    }
    cout << "Авторы, у которых в названии есть «Убийство»: ";
    for (size_t i = 0; i < authors.size(); ++i) {
        cout << (i > 0 ? ", " : "") << authors[i];
    }
    cout << '\n';
    printTable(BOOKS_HEADERS, toRows(chosen, bookRow));
}

// Варианты 10 и 14
const vector<string> EDUCATION{"высшее", "среднее специальное", "среднее"};
const vector<string> SEXES{"м", "ж"};

// Вариант 10
const int WOMEN_PENSION_AGE = 60;

struct StaffMember {
    char surname[32];
    int age;
    char education[40];
    char position[32];
    char sex[4];
};

const vector<string> STAFF_HEADERS{"Фамилия", "Возраст", "Образование", "Должность", "Пол"};

StaffMember makeStaffMember(const string& surname, int age, const string& education,
                            const string& position, const string& sex) {
    StaffMember member = emptyRecord<StaffMember>();
    setText(member.surname, sizeof(member.surname), surname);
    member.age = age;
    setText(member.education, sizeof(member.education), education);
    setText(member.position, sizeof(member.position), position);
    setText(member.sex, sizeof(member.sex), sex);
    return member;
}

void readStaffMember(StaffMember& member) {
    member = emptyRecord<StaffMember>();
    readTextField(STAFF_HEADERS[0], member.surname, sizeof(member.surname));
    readIntField(STAFF_HEADERS[1], 14, 100, member.age);
    readChoiceField(STAFF_HEADERS[2], EDUCATION, member.education, sizeof(member.education));
    readTextField(STAFF_HEADERS[3], member.position, sizeof(member.position));
    readChoiceField(STAFF_HEADERS[4], SEXES, member.sex, sizeof(member.sex));
}

vector<string> staffRow(const StaffMember& member) {
    return {member.surname, to_string(member.age), member.education, member.position, member.sex};
}

void task10() {
    vector<StaffMember> sample{
        makeStaffMember("Иванова", 59, "среднее", "бухгалтер", "ж"),
        makeStaffMember("Петрова", 59, "высшее", "экономист", "ж"),
        makeStaffMember("Сидорова", 45, "среднее специальное", "кассир", "ж"),
        makeStaffMember("Кузнецов", 59, "среднее", "водитель", "м"),
        makeStaffMember("Орлова", 59, "среднее специальное", "повар", "ж")};
    vector<StaffMember> records;
    if (!prepare(10, "Пенсия в этом году", STAFF_HEADERS, sample, readStaffMember, staffRow,
                 records)) {
        return;
    }
    vector<StaffMember> chosen;
    for (const auto& member : records) {
        if (string(member.sex) == "ж" && string(member.education) != "высшее" &&
            member.age == WOMEN_PENSION_AGE - 1) {
            chosen.push_back(member);
        }
    }
    cout << "Женщины без высшего образования, которым в этом году исполнится "
         << WOMEN_PENSION_AGE << " лет:\n";
    if (chosen.empty()) {
        cout << "  таких работников нет\n";
    } else {
        printTable(STAFF_HEADERS, toRows(chosen, staffRow));
    }
}

// Вариант 11
struct Album {
    char artist[40];
    char title[48];
    int copies;
    int year;
    double price;
};

const vector<string> ALBUMS_HEADERS{"Исполнитель", "Альбом", "Тираж", "Год выпуска",
                                    "Цена, руб."};

Album makeAlbum(const string& artist, const string& title, int copies, int year, double price) {
    Album album = emptyRecord<Album>();
    setText(album.artist, sizeof(album.artist), artist);
    setText(album.title, sizeof(album.title), title);
    album.copies = copies;
    album.year = year;
    album.price = price;
    return album;
}

void readAlbum(Album& album) {
    album = emptyRecord<Album>();
    readTextField(ALBUMS_HEADERS[0], album.artist, sizeof(album.artist));
    readTextField(ALBUMS_HEADERS[1], album.title, sizeof(album.title));
    readIntField(ALBUMS_HEADERS[2], 1, 100000000, album.copies);
    readIntField(ALBUMS_HEADERS[3], 1900, 2100, album.year);
    readRealField(ALBUMS_HEADERS[4], 0, 1000000, album.price);
}

vector<string> albumRow(const Album& album) {
    return {album.artist, album.title, to_string(album.copies), to_string(album.year),
            fixedText(album.price)};
}

void task11() {
    vector<Album> sample{makeAlbum("Квартет Бриз", "Летний свинг", 1500, THIS_YEAR, 650.0),
                         makeAlbum("Анна Рэй", "Полночь", 800, THIS_YEAR, 700.0),
                         makeAlbum("Джаз-бэнд Город", "Огни", 3000, THIS_YEAR - 1, 500.0),
                         makeAlbum("Трио Север", "Холодный блюз", 2000, THIS_YEAR, 45.0),
                         makeAlbum("Квартет Бриз", "Осень", 1200, THIS_YEAR, 50.0)};
    vector<Album> records;
    if (!prepare(11, "Джазовые альбомы этого года", ALBUMS_HEADERS, sample, readAlbum, albumRow,
                 records)) {
        return;
    }
    vector<Album> chosen;
    for (const auto& album : records) {
        if (album.year == THIS_YEAR && album.copies > 1000 && album.price >= 50) {
            chosen.push_back(album);
        }
    }
    cout << "Альбомы " << THIS_YEAR << " года тиражом больше 1000 по цене от 50 руб.:\n";
    if (chosen.empty()) {
        cout << "  таких альбомов нет\n";
    } else {
        printTable(ALBUMS_HEADERS, toRows(chosen, albumRow));
    }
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

// Вариант 13
struct Car {
    char brand[32];
    char country[32];
    char type[24];
    int year;
    double price;
};

const vector<string> CARS_HEADERS{"Марка", "Производитель (страна)", "Тип", "Год выпуска",
                                  "Цена, руб."};

Car makeCar(const string& brand, const string& country, const string& type, int year,
            double price) {
    Car car = emptyRecord<Car>();
    setText(car.brand, sizeof(car.brand), brand);
    setText(car.country, sizeof(car.country), country);
    setText(car.type, sizeof(car.type), type);
    car.year = year;
    car.price = price;
    return car;
}

void readCar(Car& car) {
    car = emptyRecord<Car>();
    readTextField(CARS_HEADERS[0], car.brand, sizeof(car.brand));
    readTextField(CARS_HEADERS[1], car.country, sizeof(car.country));
    readTextField(CARS_HEADERS[2], car.type, sizeof(car.type));
    readIntField(CARS_HEADERS[3], 1900, 2100, car.year);
    readRealField(CARS_HEADERS[4], 0, 1000000000, car.price);
}

vector<string> carRow(const Car& car) {
    return {car.brand, car.country, car.type, to_string(car.year), fixedText(car.price)};
}

void task13() {
    vector<Car> sample{makeCar("Toyota Camry", "Япония", "седан", 2018, 2100000.0),
                       makeCar("Chery Tiggo 4", "Китай", "кроссовер", 2019, 1300000.0),
                       makeCar("Lada Vesta", "Россия", "седан", 2023, 1400000.0),
                       makeCar("Kia Rio", "Корея", "седан", 2020, 1500000.0),
                       makeCar("Haval Jolion", "Китай", "кроссовер", 2021, 1900000.0),
                       makeCar("Volkswagen Polo", "Германия", "хэтчбек", 2015, 900000.0)};
    vector<Car> records;
    if (!prepare(13, "Автомобили старше 5 лет не из Китая", CARS_HEADERS, sample, readCar, carRow,
                 records)) {
        return;
    }
    vector<Car> chosen;
    for (const auto& car : records) {
        if (THIS_YEAR - car.year >= 5 && lowerText(car.country) != "китай") {
            chosen.push_back(car);
        }
    }
    cout << "Автомобили " << THIS_YEAR - 5 << " года выпуска и старше, произведённые не в Китае:\n";
    if (chosen.empty()) {
        cout << "  таких автомобилей нет\n";
    } else {
        printTable(CARS_HEADERS, toRows(chosen, carRow));
    }
}

// Вариант 14
struct StudioWorker {
    char surname[32];
    char position[48];
    char education[40];
    Date hireDate;
    char sex[4];
};

const vector<string> STUDIO_HEADERS{"Фамилия", "Должность", "Образование", "Дата приёма", "Пол"};

StudioWorker makeStudioWorker(const string& surname, const string& position,
                              const string& education, Date hireDate, const string& sex) {
    StudioWorker worker = emptyRecord<StudioWorker>();
    setText(worker.surname, sizeof(worker.surname), surname);
    setText(worker.position, sizeof(worker.position), position);
    setText(worker.education, sizeof(worker.education), education);
    worker.hireDate = hireDate;
    setText(worker.sex, sizeof(worker.sex), sex);
    return worker;
}

void readStudioWorker(StudioWorker& worker) {
    worker = emptyRecord<StudioWorker>();
    readTextField(STUDIO_HEADERS[0], worker.surname, sizeof(worker.surname));
    readTextField(STUDIO_HEADERS[1], worker.position, sizeof(worker.position));
    readChoiceField(STUDIO_HEADERS[2], EDUCATION, worker.education, sizeof(worker.education));
    readDateField(STUDIO_HEADERS[3], worker.hireDate);
    readChoiceField(STUDIO_HEADERS[4], SEXES, worker.sex, sizeof(worker.sex));
}

vector<string> studioRow(const StudioWorker& worker) {
    return {worker.surname, worker.position, worker.education, formatDate(worker.hireDate),
            worker.sex};
}

void task14() {
    vector<StudioWorker> sample{
        makeStudioWorker("Орлов", "инженер", "среднее специальное", {12, 3, 2015}, "м"),
        makeStudioWorker("Белова", "инженер", "высшее", {1, 9, 2018}, "ж"),
        makeStudioWorker("Котов", "оператор", "среднее", {17, 2, 2020}, "м"),
        makeStudioWorker("Зайцева", "инженер видеомонтажа", "среднее", {7, 6, 2021}, "ж"),
        makeStudioWorker("Лебедев", "режиссёр", "высшее", {23, 11, 2012}, "м")};
    vector<StudioWorker> records;
    if (!prepare(14, "Инженеры без высшего образования", STUDIO_HEADERS, sample,
                 readStudioWorker, studioRow, records)) {
        return;
    }
    vector<StudioWorker> chosen;
    for (const auto& worker : records) {
        if (containsText(worker.position, "инженер") && string(worker.education) != "высшее") {
            chosen.push_back(worker);
        }
    }
    cout << "Инженеры без высшего образования:\n";
    if (chosen.empty()) {
        cout << "  таких работников нет\n";
    } else {
        printTable(STUDIO_HEADERS, toRows(chosen, studioRow));
    }
}

// Вариант 15
struct Student {
    char surname[32];
    char group[16];
    double averageMark;
    char form[24];
    int missed;
};

const vector<string> STUDENTS_HEADERS{"Фамилия", "Группа", "Средний балл", "Форма", "Пропусков"};
const vector<string> FORMS{"бюджет", "контракт"};

Student makeStudent(const string& surname, const string& group, double averageMark,
                    const string& form, int missed) {
    Student student = emptyRecord<Student>();
    setText(student.surname, sizeof(student.surname), surname);
    setText(student.group, sizeof(student.group), group);
    student.averageMark = averageMark;
    setText(student.form, sizeof(student.form), form);
    student.missed = missed;
    return student;
}

void readStudent(Student& student) {
    student = emptyRecord<Student>();
    readTextField(STUDENTS_HEADERS[0], student.surname, sizeof(student.surname));
    readTextField(STUDENTS_HEADERS[1], student.group, sizeof(student.group));
    readRealField(STUDENTS_HEADERS[2], 2, 5, student.averageMark);
    readChoiceField(STUDENTS_HEADERS[3], FORMS, student.form, sizeof(student.form));
    readIntField(STUDENTS_HEADERS[4], 0, 1000, student.missed);
}

vector<string> studentRow(const Student& student) {
    return {student.surname, student.group, fixedText(student.averageMark), student.form,
            to_string(student.missed)};
}

void task15() {
    vector<Student> sample{makeStudent("Иванов", "101", 4.8, "контракт", 2),
                           makeStudent("Петров", "101", 4.5, "контракт", 4),
                           makeStudent("Сидорова", "102", 4.9, "бюджет", 0),
                           makeStudent("Кузнецов", "102", 4.7, "контракт", 5),
                           makeStudent("Смирнова", "103", 4.3, "контракт", 1)};
    vector<Student> records;
    if (!prepare(15, "Успевающие студенты-контрактники", STUDENTS_HEADERS, sample, readStudent,
                 studentRow, records)) {
        return;
    }
    vector<Student> chosen;
    for (const auto& student : records) {
        if (string(student.form) == "контракт" && student.averageMark >= 4.5 &&
            student.missed < 5) {
            chosen.push_back(student);
        }
    }
    cout << "Контрактники со средним баллом от 4.5 и меньше 5 пропусков:\n";
    if (chosen.empty()) {
        cout << "  таких студентов нет\n";
    } else {
        printTable(STUDENTS_HEADERS, toRows(chosen, studentRow));
    }
}

// Вариант 16
const string CAPITAL = "москва";

struct Flight {
    char number[16];
    char airline[32];
    char city[32];
    Time departure;
    double price;
};

const vector<string> FLIGHTS_HEADERS{"Рейс", "Авиакомпания", "Город", "Вылет", "Цена, руб."};

Flight makeFlight(const string& number, const string& airline, const string& city, Time departure,
                  double price) {
    Flight flight = emptyRecord<Flight>();
    setText(flight.number, sizeof(flight.number), number);
    setText(flight.airline, sizeof(flight.airline), airline);
    setText(flight.city, sizeof(flight.city), city);
    flight.departure = departure;
    flight.price = price;
    return flight;
}

void readFlight(Flight& flight) {
    flight = emptyRecord<Flight>();
    readTextField(FLIGHTS_HEADERS[0], flight.number, sizeof(flight.number));
    readTextField(FLIGHTS_HEADERS[1], flight.airline, sizeof(flight.airline));
    readTextField(FLIGHTS_HEADERS[2], flight.city, sizeof(flight.city));
    readTimeField(FLIGHTS_HEADERS[3], flight.departure);
    readRealField(FLIGHTS_HEADERS[4], 0, 10000000, flight.price);
}

vector<string> flightRow(const Flight& flight) {
    return {flight.number, flight.airline, flight.city, formatTime(flight.departure),
            fixedText(flight.price)};
}

void task16() {
    vector<Flight> sample{makeFlight("SU 1234", "Аэрофлот", "Москва", {14, 30}, 8500.0),
                          makeFlight("S7 101", "S7 Airlines", "Москва", {12, 0}, 9900.0),
                          makeFlight("DP 405", "Победа", "Москва", {18, 45}, 4500.0),
                          makeFlight("UT 263", "Ютэйр", "Сочи", {15, 10}, 12000.0),
                          makeFlight("SU 1500", "Аэрофлот", "Москва", {9, 0}, 15000.0),
                          makeFlight("FV 6012", "Россия", "Москва", {20, 10}, 10200.0)};
    vector<Flight> records;
    if (!prepare(16, "Самый дорогой рейс в столицу после 12:00", FLIGHTS_HEADERS, sample,
                 readFlight, flightRow, records)) {
        return;
    }
    const Flight* best = nullptr;
    for (const auto& flight : records) {
        int minutes = flight.departure.hours * 60 + flight.departure.minutes;
        if (lowerText(flight.city) == CAPITAL && minutes > 12 * 60 &&
            (best == nullptr || flight.price > best->price)) {
            best = &flight;
        }
    }
    if (best == nullptr) {
        cout << "Рейсов в Москву после 12:00 нет\n";
        return;
    }
    cout << "Самый дорогой рейс в Москву после 12:00:\n";
    printCard(FLIGHTS_HEADERS, flightRow(*best));
}

// Вариант 17
struct Product {
    char name[40];
    char category[32];
    char country[24];
    double price;
    int warranty;
};

const vector<string> PRODUCTS_HEADERS{"Товар", "Категория", "Страна", "Цена, руб.",
                                      "Гарантия, мес."};

Product makeProduct(const string& name, const string& category, const string& country,
                    double price, int warranty) {
    Product product = emptyRecord<Product>();
    setText(product.name, sizeof(product.name), name);
    setText(product.category, sizeof(product.category), category);
    setText(product.country, sizeof(product.country), country);
    product.price = price;
    product.warranty = warranty;
    return product;
}

void readProduct(Product& product) {
    product = emptyRecord<Product>();
    readTextField(PRODUCTS_HEADERS[0], product.name, sizeof(product.name));
    readTextField(PRODUCTS_HEADERS[1], product.category, sizeof(product.category));
    readTextField(PRODUCTS_HEADERS[2], product.country, sizeof(product.country));
    readRealField(PRODUCTS_HEADERS[3], 0, 10000000, product.price);
    readIntField(PRODUCTS_HEADERS[4], 0, 240, product.warranty);
}

vector<string> productRow(const Product& product) {
    return {product.name, product.category, product.country, fixedText(product.price),
            to_string(product.warranty)};
}

void task17() {
    vector<Product> sample{makeProduct("Смартфон Nova", "смартфоны", "Китай", 25990.0, 12),
                           makeProduct("Ноутбук Pro 14", "ноутбуки", "Китай", 89990.0, 24),
                           makeProduct("Телевизор 55", "телевизоры", "Корея", 64990.0, 36),
                           makeProduct("Наушники Air", "аудио", "Китай", 7990.0, 12),
                           makeProduct("Холодильник", "крупная техника", "Беларусь", 54990.0, 36),
                           makeProduct("Фен Breeze", "мелкая техника", "Россия", 3490.0, 24)};
    vector<Product> records;
    if (!prepare(17, "Товары с долгой гарантией дороже среднего", PRODUCTS_HEADERS, sample,
                 readProduct, productRow, records)) {
        return;
    }
    double total = 0;
    for (const auto& product : records) {
        total += product.price;
    }
    double average = total / records.size();
    vector<Product> chosen;
    for (const auto& product : records) {
        if (product.warranty >= 24 && product.price > average) {
            chosen.push_back(product);
        }
    }
    cout << "Средняя цена по магазину: " << fixedText(average) << " руб.\n";
    cout << "Товары с гарантией от 24 месяцев дороже средней цены:\n";
    if (chosen.empty()) {
        cout << "  таких товаров нет\n";
    } else {
        printTable(PRODUCTS_HEADERS, toRows(chosen, productRow));
    }
}

// Вариант 18
struct Patient {
    char surname[32];
    int age;
    char diagnosis[64];
    Date lastVisit;
    char doctor[40];
};

const vector<string> PATIENTS_HEADERS{"Фамилия", "Возраст", "Диагноз", "Последний приём",
                                      "Врач"};

Patient makePatient(const string& surname, int age, const string& diagnosis, Date lastVisit,
                    const string& doctor) {
    Patient patient = emptyRecord<Patient>();
    setText(patient.surname, sizeof(patient.surname), surname);
    patient.age = age;
    setText(patient.diagnosis, sizeof(patient.diagnosis), diagnosis);
    patient.lastVisit = lastVisit;
    setText(patient.doctor, sizeof(patient.doctor), doctor);
    return patient;
}

void readPatient(Patient& patient) {
    patient = emptyRecord<Patient>();
    readTextField(PATIENTS_HEADERS[0], patient.surname, sizeof(patient.surname));
    readIntField(PATIENTS_HEADERS[1], 0, 130, patient.age);
    readTextField(PATIENTS_HEADERS[2], patient.diagnosis, sizeof(patient.diagnosis));
    readDateField(PATIENTS_HEADERS[3], patient.lastVisit);
    readTextField(PATIENTS_HEADERS[4], patient.doctor, sizeof(patient.doctor));
}

vector<string> patientRow(const Patient& patient) {
    return {patient.surname, to_string(patient.age), patient.diagnosis,
            formatDate(patient.lastVisit), patient.doctor};
}

void task18() {
    vector<Patient> sample{
        makePatient("Иванов", 55, "гипертония 2 степени", {12, 11, 2026}, "Смирнова А. В."),
        makePatient("Петрова", 38, "гипертония", {3, 10, 2026}, "Смирнова А. В."),
        makePatient("Сидоров", 62, "артериальная гипертония", {21, 9, 2026}, "Орлов Д. С."),
        makePatient("Кузнецова", 47, "ОРВИ", {1, 12, 2026}, "Орлов Д. С."),
        makePatient("Морозов", 41, "Гипертония, диабет", {14, 8, 2026}, "Смирнова А. В.")};
    vector<Patient> records;
    if (!prepare(18, "Пациенты старше 40 с гипертонией", PATIENTS_HEADERS, sample, readPatient,
                 patientRow, records)) {
        return;
    }
    vector<Patient> chosen;
    for (const auto& patient : records) {
        if (patient.age > 40 && containsText(patient.diagnosis, "гипертония")) {
            chosen.push_back(patient);
        }
    }
    cout << "Пациенты старше 40 лет с гипертонией:\n";
    if (chosen.empty()) {
        cout << "  таких пациентов нет\n";
    } else {
        printTable(PATIENTS_HEADERS, toRows(chosen, patientRow));
    }
}

// Вариант 19
struct Film {
    char title[48];
    char genre[32];
    int duration;
    int year;
    double price;
};

const vector<string> FILMS_HEADERS{"Фильм", "Жанр", "Длительность, мин", "Год выхода",
                                   "Билет, руб."};

Film makeFilm(const string& title, const string& genre, int duration, int year, double price) {
    Film film = emptyRecord<Film>();
    setText(film.title, sizeof(film.title), title);
    setText(film.genre, sizeof(film.genre), genre);
    film.duration = duration;
    film.year = year;
    film.price = price;
    return film;
}

void readFilm(Film& film) {
    film = emptyRecord<Film>();
    readTextField(FILMS_HEADERS[0], film.title, sizeof(film.title));
    readTextField(FILMS_HEADERS[1], film.genre, sizeof(film.genre));
    readIntField(FILMS_HEADERS[2], 1, 1000, film.duration);
    readIntField(FILMS_HEADERS[3], 1895, 2100, film.year);
    readRealField(FILMS_HEADERS[4], 0, 100000, film.price);
}

vector<string> filmRow(const Film& film) {
    return {film.title, film.genre, to_string(film.duration), to_string(film.year),
            fixedText(film.price)};
}

void task19() {
    vector<Film> sample{makeFilm("Холоп 2", "комедия", 110, 2024, 450.0),
                        makeFilm("Майор Гром", "боевик", 137, 2021, 400.0),
                        makeFilm("Бременские музыканты", "комедия", 114, 2024, 500.0),
                        makeFilm("Иван Васильевич", "комедия", 88, 1973, 250.0),
                        makeFilm("Самый лучший день", "комедия", 115, 2015, 300.0),
                        makeFilm("Последний богатырь", "фэнтези", 115, 2021, 420.0)};
    vector<Film> records;
    if (!prepare(19, "Самая длинная комедия с 2020 года", FILMS_HEADERS, sample, readFilm, filmRow,
                 records)) {
        return;
    }
    const Film* best = nullptr;
    for (const auto& film : records) {
        if (containsText(film.genre, "комеди") && film.year >= 2020 &&
            (best == nullptr || film.duration > best->duration)) {
            best = &film;
        }
    }
    if (best == nullptr) {
        cout << "Комедий 2020 года и новее нет\n";
        return;
    }
    cout << "Самая продолжительная комедия, вышедшая не ранее 2020 года:\n";
    printCard(FILMS_HEADERS, filmRow(*best));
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

    while (true) {
        cout << "\n==================================================\n";
        cout << " 1. Товары: общая и средняя стоимость\n";
        cout << " 2. Склад: самый дорогой товар\n";
        cout << " 3. Завод: зарплата слесарей\n";
        cout << " 4. Мониторы от 19 дюймов\n";
        cout << " 5. Телевизоры Samsung больше 32 дюймов\n";
        cout << " 6. Самый производительный компьютер\n";
        cout << " 7. Компьютеры Asus быстрее 2 ГГц\n";
        cout << " 8. Лучший нападающий за 5 игр\n";
        cout << " 9. Книги со словом «Убийство»\n";
        cout << "10. Пенсия в этом году\n";
        cout << "11. Джазовые альбомы этого года\n";
        cout << "12. Молодые сотрудники с высокой зарплатой\n";
        cout << "13. Автомобили старше 5 лет не из Китая\n";
        cout << "14. Инженеры без высшего образования\n";
        cout << "15. Успевающие контрактники\n";
        cout << "16. Дорогой рейс в столицу после 12:00\n";
        cout << "17. Долгая гарантия и цена выше средней\n";
        cout << "18. Пациенты с гипертонией старше 40\n";
        cout << "19. Самая длинная комедия с 2020 года\n";
        cout << "20. Лучший бегун на 100 м младше 23 лет\n";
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
