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

const string LINES_FILE = "lines.txt";
const int LINES_COUNT = 5;

void task06() {
    ofstream outFile(LINES_FILE);
    if (!outFile) {
        cout << "Не удалось создать файл " << LINES_FILE << "\n";
        return;
    }

    cout << "Введите " << LINES_COUNT << " строк\n";
    string line;
    for (int i = 1; i <= LINES_COUNT; ++i) {
        if (!readLine("Строка " + to_string(i) + ": ", line)) {
            break;
        }
        outFile << line << '\n';
    }
    outFile.close();   // закрываем, чтобы данные точно оказались на диске

    ifstream inFile(LINES_FILE);
    if (!inFile) {
        cout << "Не удалось открыть файл " << LINES_FILE << "\n";
        return;
    }

    cout << "\nСодержимое файла " << LINES_FILE << ":\n";
    int number = 0;
    while (readFileLine(inFile, line)) {
        cout << right << setw(3) << ++number << ". " << line << "\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task06();
    return 0;
}
