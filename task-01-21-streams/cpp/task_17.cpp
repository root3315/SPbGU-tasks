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

// Переводит строку в число строковым потоком; лишние символы после числа — ошибка
template <typename T>
bool parseNumber(const string& text, T& value) {
    istringstream iss(text);
    char extra;
    return (iss >> value) && !(iss >> extra);
}

void task17() {
    string line;
    if (!readLine("Введите числа через пробел:\n", line)) {
        return;
    }

    // Строка становится потоком, >> достаёт из неё слово за словом
    istringstream iss(line);
    string word;
    double sum = 0;
    int count = 0;
    while (iss >> word) {
        double value;
        if (parseNumber(word, value)) {
            sum += value;
            ++count;
        } else {
            cout << "Пропущено не число: " << word << "\n";
        }
    }

    if (count == 0) {
        cout << "Чисел нет\n";
        return;
    }
    cout << "Чисел:   " << count << "\n";
    cout << "Сумма:   " << sum << "\n";
    cout << "Среднее: " << fixed << setprecision(3) << sum / count << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task17();
    return 0;
}
