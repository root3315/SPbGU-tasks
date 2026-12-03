#include <iomanip>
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

// Запрашивает целое число из диапазона, пока не введут верно; false — ввод закрыт
bool readInt(const string& prompt, int minValue, int maxValue, int& value) {
    string line;
    while (readLine(prompt, line)) {
        if (parseNumber(line, value) && value >= minValue && value <= maxValue) {
            return true;
        }
        cout << "Ошибка: нужно целое число от " << minValue << " до " << maxValue << "\n";
    }
    return false;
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

const int PERSON_NAME_WIDTH = 20;
const int PERSON_AGE_WIDTH = 10;
const int PERSON_HEIGHT_WIDTH = 12;

string personBorder() {
    return "+" + string(PERSON_NAME_WIDTH, '-') + "+" + string(PERSON_AGE_WIDTH, '-') +
           "+" + string(PERSON_HEIGHT_WIDTH, '-') + "+";
}

void task01() {
    string name;
    while (true) {
        if (!readLine("Имя: ", name)) {
            return;
        }
        name = trim(name);
        if (!name.empty() && utf8Length(name) <= size_t(PERSON_NAME_WIDTH)) {
            break;
        }
        cout << "Ошибка: имя должно содержать от 1 до " << PERSON_NAME_WIDTH << " символов\n";
    }

    int age;
    double height;
    if (!readInt("Возраст (полных лет): ", 0, 150, age) ||
        !readDouble("Рост (см): ", 30, 300, height)) {
        return;
    }

    // Фиксированная ширина столбцов (setw) и выравнивание по правому краю (right)
    cout << "\n" << personBorder() << "\n";
    cout << "|" << right
         << setw(cellWidth("Имя", PERSON_NAME_WIDTH)) << "Имя" << "|"
         << setw(cellWidth("Возраст", PERSON_AGE_WIDTH)) << "Возраст" << "|"
         << setw(cellWidth("Рост, см", PERSON_HEIGHT_WIDTH)) << "Рост, см" << "|\n";
    cout << personBorder() << "\n";
    cout << "|" << right
         << setw(cellWidth(name, PERSON_NAME_WIDTH)) << name << "|"
         << setw(PERSON_AGE_WIDTH) << age << "|"
         << setw(PERSON_HEIGHT_WIDTH) << fixed << setprecision(1) << height << "|\n";
    cout << personBorder() << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task01();
    return 0;
}
