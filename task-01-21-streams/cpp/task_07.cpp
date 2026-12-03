#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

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

void task07() {
    string fileName;
    if (!readFileName("Файл с числами", "numbers.txt", fileName)) {
        return;
    }
    ifstream inFile(fileName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << fileName << "\n";
        return;
    }

    long long sum = 0;   // long long, чтобы сумма не переполнилась
    int minValue = 0, maxValue = 0, count = 0;
    string word;
    // Оператор >> читает файл по словам, пропуская пробелы и переводы строк
    while (inFile >> word) {
        int value;
        if (!parseNumber(word, value)) {
            cout << "Пропущено не целое число: " << word << "\n";
            continue;
        }
        if (count == 0 || value < minValue) minValue = value;
        if (count == 0 || value > maxValue) maxValue = value;
        sum += value;
        ++count;
    }

    if (count == 0) {
        cout << "В файле нет целых чисел\n";
        return;
    }
    cout << "Чисел:    " << count << "\n";
    cout << "Сумма:    " << sum << "\n";
    cout << "Минимум:  " << minValue << "\n";
    cout << "Максимум: " << maxValue << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task07();
    return 0;
}
