#include <cmath>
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

const double EQUATION_EPS = 1e-12;

bool readCoefficient(const string& name, double& value) {
    string line;
    while (readLine("Коэффициент " + name + ": ", line)) {
        if (parseNumber(line, value)) {
            return true;
        }
        cout << "Ошибка: нужно число\n";
    }
    return false;
}

// Убирает "-0.0000", когда результат равен нулю
double withoutNegativeZero(double value) {
    return value == 0.0 ? 0.0 : value;
}

void solveLinear(double b, double c) {
    cout << "a = 0, уравнение линейное: bx + c = 0\n";
    if (fabs(b) < EQUATION_EPS) {
        cout << (fabs(c) < EQUATION_EPS ? "Решение — любое число\n" : "Решений нет\n");
        return;
    }
    cout << "x = " << withoutNegativeZero(-c / b) << "\n";
}

void solveQuadratic(double a, double b, double c) {
    double d = b * b - 4 * a * c;
    cout << "Дискриминант D = " << withoutNegativeZero(d) << "\n";

    if (d > EQUATION_EPS) {
        double sqrtD = sqrt(d);
        cout << "D > 0, два действительных корня\n";
        cout << "x1 = " << withoutNegativeZero((-b + sqrtD) / (2 * a)) << "\n";
        cout << "x2 = " << withoutNegativeZero((-b - sqrtD) / (2 * a)) << "\n";
    } else if (d >= -EQUATION_EPS) {
        cout << "D = 0, один корень\n";
        cout << "x = " << withoutNegativeZero(-b / (2 * a)) << "\n";
    } else {
        double re = withoutNegativeZero(-b / (2 * a));
        double im = sqrt(-d) / (2 * fabs(a));
        cout << "D < 0, действительных корней нет, комплексные корни:\n";
        cout << "x1 = " << re << " + " << im << "i\n";
        cout << "x2 = " << re << " - " << im << "i\n";
    }
}

void task03() {
    cout << "Уравнение ax^2 + bx + c = 0\n";
    double a, b, c;
    if (!readCoefficient("a", a) || !readCoefficient("b", b) || !readCoefficient("c", c)) {
        return;
    }

    // Дальше все числа: фиксированная точка и 4 знака после запятой
    cout << fixed << setprecision(4);
    cout << "\n" << a << "x^2 + (" << b << ")x + (" << c << ") = 0\n";
    if (fabs(a) < EQUATION_EPS) {
        solveLinear(b, c);
    } else {
        solveQuadratic(a, b, c);
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task03();
    return 0;
}
