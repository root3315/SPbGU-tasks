#include <cctype>
#include <fstream>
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

bool isAsciiWordChar(unsigned char ch) {
    return ch < 0x80 && (isalnum(ch) || ch == '_');
}

// Первый байт русской буквы в UTF-8 — от 0xD0 до 0xD3
bool isCyrillicLead(unsigned char ch) {
    return ch >= 0xD0 && ch <= 0xD3;
}

// Стоит ли перед позицией pos буква, цифра или '_'
bool wordCharBefore(const string& line, size_t pos) {
    if (pos == 0) {
        return false;
    }
    unsigned char prev = line[pos - 1];
    if (prev < 0x80) {
        return isAsciiWordChar(prev);
    }
    return pos >= 2 && (prev & 0xC0) == 0x80 && isCyrillicLead(line[pos - 2]);
}

// Начинается ли с позиции pos буква, цифра или '_'
bool wordCharAt(const string& line, size_t pos) {
    if (pos >= line.size()) {
        return false;
    }
    unsigned char ch = line[pos];
    return ch < 0x80 ? isAsciiWordChar(ch) : isCyrillicLead(ch);
}

// Заменяет все вхождения слова целиком; возвращает число замен
int replaceWord(string& line, const string& from, const string& to) {
    int replaced = 0;
    size_t pos = line.find(from);
    while (pos != string::npos) {
        if (!wordCharBefore(line, pos) && !wordCharAt(line, pos + from.size())) {
            line.replace(pos, from.size(), to);
            ++replaced;
            pos = line.find(from, pos + to.size());
        } else {
            pos = line.find(from, pos + 1);   // это часть другого слова
        }
    }
    return replaced;
}

bool readWord(const string& prompt, string& word) {
    while (readLine(prompt, word)) {
        word = trim(word);
        if (!word.empty()) {
            return true;
        }
        cout << "Ошибка: слово не может быть пустым\n";
    }
    return false;
}

void task10() {
    string inName, outName, from, to;
    if (!readFileName("Исходный файл", "text.txt", inName)) {
        return;
    }
    ifstream inFile(inName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << inName << "\n";
        return;
    }
    if (!readFileName("Новый файл", "result.txt", outName) ||
        !readWord("Какое слово заменить: ", from) ||
        !readWord("На что заменить: ", to)) {
        return;
    }

    ofstream outFile(outName);
    if (!outFile) {
        cout << "Не удалось создать файл " << outName << "\n";
        return;
    }

    string line;
    int total = 0;
    while (readFileLine(inFile, line)) {
        total += replaceWord(line, from, to);
        outFile << line << '\n';
    }
    cout << "\nЗамен: " << total << ", результат записан в " << outName << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task10();
    return 0;
}
