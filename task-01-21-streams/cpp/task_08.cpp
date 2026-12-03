#include <cctype>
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

void task08() {
    string fileName;
    if (!readFileName("Файл", "text.txt", fileName)) {
        return;
    }
    // Двоичный режим: считаем байты файла как есть, без замены \r\n
    ifstream inFile(fileName, ios::binary);
    if (!inFile) {
        cout << "Не удалось открыть файл " << fileName << "\n";
        return;
    }

    long long lines = 0, words = 0, bytes = 0, chars = 0;
    bool insideWord = false;
    char ch;
    while (inFile.get(ch)) {
        unsigned char byte = static_cast<unsigned char>(ch);
        ++bytes;
        if ((byte & 0xC0) != 0x80) {
            ++chars;              // байт продолжения UTF-8 не начинает новый символ
        }
        if (ch == '\n') {
            ++lines;              // как в wc: строка — это перевод строки
        }
        if (isspace(byte)) {
            insideWord = false;
        } else if (!insideWord) {
            insideWord = true;
            ++words;
        }
    }

    cout << "Строк:    " << lines << "\n";
    cout << "Слов:     " << words << "\n";
    cout << "Символов: " << chars << "\n";
    cout << "Байт:     " << bytes << "\n";
    cout << "\nКак в wc:" << right << setw(8) << lines << setw(8) << words
         << setw(8) << bytes << " " << fileName << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task08();
    return 0;
}
