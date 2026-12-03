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

// Читает строку целиком; false, если ввод закрыт
bool readLine(const string& prompt, string& line) {
    cout << prompt;
    if (!getline(cin, line)) {
        cout << '\n';
        return false;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

// getline для файлов: убирает '\r', если файл сохранён с концами строк Windows
bool readFileLine(istream& in, string& line) {
    if (!getline(in, line)) {
        return false;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t");
    if (first == string::npos) {
        return "";
    }
    size_t last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

// Переводит строку в число строковым потоком; лишние символы после числа — ошибка
template <typename T>
bool parseNumber(const string& text, T& value) {
    istringstream iss(text);
    char extra;
    return (iss >> value) && !(iss >> extra);
}

// То же для вещественного числа
bool readDouble(const string& prompt, double minValue, double maxValue, double& value) {
    string line;
    while (readLine(prompt, line)) {
        if (parseNumber(line, value) && value >= minValue && value <= maxValue) {
            return true;
        }
        cout << "Ошибка: нужно число от " << minValue << " до " << maxValue << "\n";
    }
    return false;
}

// Имя файла; пустой ввод — имя по умолчанию
bool readFileName(const string& prompt, const string& defaultName, string& name) {
    if (!readLine(prompt + " (Enter — " + defaultName + "): ", name)) {
        return false;
    }
    name = trim(name);
    if (name.empty()) {
        name = defaultName;
    }
    return true;
}

// Число символов в строке UTF-8: байты продолжения (10xxxxxx) не считаются
size_t utf8Length(const string& text) {
    size_t count = 0;
    for (unsigned char ch : text) {
        if ((ch & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

// setw считает байты, а русская буква в UTF-8 занимает два байта.
// Поправка на лишние байты выравнивает столбцы по символам.
int cellWidth(const string& text, int width) {
    return width + static_cast<int>(text.size() - utf8Length(text));
}

struct Product {
    string article;
    string name;
    double price;
    int quantity;
};

// Разбор строки "артикул;название;цена;количество" через istringstream
bool parseProduct(const string& line, Product& product) {
    istringstream iss(line);
    string priceText, quantityText;
    if (!getline(iss, product.article, ';') || !getline(iss, product.name, ';') ||
        !getline(iss, priceText, ';') || !getline(iss, quantityText)) {
        return false;
    }
    product.article = trim(product.article);
    product.name = trim(product.name);
    return !product.article.empty() && parseNumber(priceText, product.price) &&
           parseNumber(quantityText, product.quantity) && product.price >= 0 && product.quantity >= 0;
}

void task21() {
    string inName, outName;
    if (!readFileName("База товаров", "products.txt", inName)) {
        return;
    }
    ifstream inFile(inName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << inName << "\n";
        return;
    }

    vector<Product> products;
    string line;
    int lineNumber = 0;
    while (readFileLine(inFile, line)) {
        ++lineNumber;
        Product product;
        if (parseProduct(line, product)) {
            products.push_back(product);
        } else if (!trim(line).empty()) {
            cout << "Строка " << lineNumber << " пропущена: " << line << "\n";
        }
    }
    cout << "Загружено товаров: " << products.size() << "\n";
    if (products.empty()) {
        return;
    }

    double threshold;
    if (!readDouble("Пороговая цена: ", 0, 1e9, threshold) ||
        !readFileName("Файл отчёта", "filtered_report.txt", outName)) {
        return;
    }

    // Отчёт сначала собирается в памяти строковым потоком
    ostringstream report;
    const string doubleLine(80, '='), singleLine(80, '-');
    int found = 0;
    double totalValue = 0;
    report << fixed << setprecision(2);
    report << doubleLine << "\nТОВАРЫ ДОРОЖЕ " << threshold << "\n" << doubleLine << "\n";
    report << left << setw(cellWidth("Артикул", 12)) << "Артикул" << setw(cellWidth("Наименование", 30)) << "Наименование"
           << right << setw(cellWidth("Цена", 12)) << "Цена"
           << setw(cellWidth("Кол-во", 10)) << "Кол-во"
           << setw(cellWidth("Сумма", 16)) << "Сумма" << "\n" << singleLine << "\n";
    for (const Product& p : products) {
        if (p.price <= threshold) {
            continue;
        }
        double value = p.price * p.quantity;
        totalValue += value;
        ++found;
        report << left << setw(cellWidth(p.article, 12)) << p.article
               << setw(cellWidth(p.name, 30)) << p.name
               << right << setw(12) << p.price << setw(10) << p.quantity << setw(16) << value << "\n";
    }
    report << singleLine << "\n";
    if (found == 0) {
        report << "Таких товаров нет\n";
    } else {
        report << "Найдено позиций: " << found << "\nОбщая стоимость: " << totalValue << "\n";
    }
    report << doubleLine << "\n";

    ofstream outFile(outName);
    if (!outFile) {
        cout << "Не удалось создать файл " << outName << "\n";
        return;
    }
    outFile << report.str();
    cout << "\nОтчёт записан в " << outName << ":\n\n" << report.str();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task21();
    return 0;
}
