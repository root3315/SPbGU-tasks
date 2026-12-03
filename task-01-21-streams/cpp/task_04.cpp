#include <cctype>
#include <iostream>
#include <limits>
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

string trim(const string& text) {
    size_t first = text.find_first_not_of(" \t");
    if (first == string::npos) {
        return "";
    }
    size_t last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

// Число должно занимать слово целиком: "12abc" — тоже ошибка
bool readWholeInt(int& value) {
    if (!(cin >> value)) {
        return false;
    }
    int next = cin.peek();
    if (next != EOF && !isspace(next)) {
        cin.setstate(ios::failbit);   // помечаем поток как сбойный вручную
        return false;
    }
    return true;
}

void task04() {
    cout << "Вводите целые числа через пробел или Enter.\n";
    cout << "Буквы, дробь или слишком большое число останавливают ввод.\n";

    vector<int> numbers;
    int value;
    while (true) {
        cout << "Число #" << numbers.size() + 1 << ": ";
        if (readWholeInt(value)) {
            numbers.push_back(value);
            continue;
        }
        if (cin.eof()) {
            cout << "\n";
            break;
        }

        cout << "Ошибка ввода: cin.fail() = " << cin.fail() << "\n";
        cin.clear();                                          // сбрасываем флаги ошибок
        cin.ignore(numeric_limits<streamsize>::max(), '\n');  // выбрасываем остаток строки
        cout << "Сброс: cin.clear() и cin.ignore(), cin.good() = " << cin.good() << "\n";

        string answer;
        if (!readLine("Продолжить ввод? (y/n): ", answer) || (trim(answer) != "y" && trim(answer) != "Y")) {
            break;
        }
    }

    long long sum = 0;
    cout << "\nВведено чисел: " << numbers.size() << "\n";
    if (!numbers.empty()) {
        cout << "Числа:";
        for (int number : numbers) {
            cout << " " << number;
            sum += number;
        }
        cout << "\nСумма: " << sum << "\n";
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task04();
    return 0;
}
