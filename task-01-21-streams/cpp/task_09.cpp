#include <fstream>
#include <iomanip>
#include <iostream>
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

void task09() {
    string inName, outName, keyword;
    if (!readFileName("Исходный файл", "input.txt", inName)) {
        return;
    }
    ifstream inFile(inName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << inName << "\n";
        return;
    }
    if (!readFileName("Новый файл", "filtered.txt", outName)) {
        return;
    }
    while (true) {
        if (!readLine("Ключевое слово: ", keyword)) {
            return;
        }
        keyword = trim(keyword);
        if (!keyword.empty()) {
            break;
        }
        cout << "Ошибка: ключевое слово не может быть пустым\n";
    }

    ofstream outFile(outName);
    if (!outFile) {
        cout << "Не удалось создать файл " << outName << "\n";
        return;
    }

    string line;
    int lineNumber = 0, found = 0;
    cout << "\nСтроки со словом \"" << keyword << "\":\n";
    while (readFileLine(inFile, line)) {
        ++lineNumber;
        if (line.find(keyword) != string::npos) {
            outFile << line << '\n';
            ++found;
            cout << right << setw(4) << lineNumber << ": " << line << "\n";
        }
    }
    cout << "Просмотрено строк: " << lineNumber << ", записано в " << outName << ": " << found << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task09();
    return 0;
}
