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

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task17();
    return 0;
}
