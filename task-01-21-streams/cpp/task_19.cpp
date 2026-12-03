#include <ctime>
#include <fstream>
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

const string LOG_FILE = "operations.log";

tm currentTime() {
    time_t now = time(nullptr);
    tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return local;
}

// Дата, код операции и сумма разных типов собираются в одну строку
string formatOperation(const tm& date, int code, double amount) {
    ostringstream oss;
    oss << put_time(&date, "%d.%m.%Y %H:%M:%S")
        << " | операция " << setfill('0') << setw(4) << code << setfill(' ')
        << " | сумма " << setw(12) << fixed << setprecision(2) << amount << " руб.";
    return oss.str();
}

bool readAmount(double& amount) {
    string line;
    while (readLine("Сумма: ", line)) {
        if (parseNumber(line, amount) && amount > 0) {
            return true;
        }
        cout << "Ошибка: сумма должна быть положительным числом\n";
    }
    return false;
}

void task19() {
    ofstream logFile(LOG_FILE, ios::app);   // app — дописываем в конец лога
    if (!logFile) {
        cout << "Не удалось открыть файл " << LOG_FILE << "\n";
        return;
    }

    int written = 0;
    while (true) {
        int code;
        double amount;
        if (!readInt("Код операции (0 — конец): ", 0, 9999, code) || code == 0 || !readAmount(amount)) {
            break;
        }
        string entry = formatOperation(currentTime(), code, amount);
        logFile << entry << '\n';
        ++written;
        cout << "В лог: " << entry << "\n";
    }
    cout << "Записано операций: " << written << " (файл " << LOG_FILE << ")\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task19();
    return 0;
}
