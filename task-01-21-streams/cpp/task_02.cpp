#include <iomanip>
#include <iostream>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

const int TABLE_SIZE = 10;
const int TABLE_CELL = 5;

// Горизонтальная линия: setfill('-') заполняет всё поле ширины setw
void printTableSeparator() {
    cout << setfill(' ') << setw(TABLE_CELL) << "" << "-+"
         << setfill('-') << setw(TABLE_SIZE * TABLE_CELL) << ""
         << setfill(' ') << "\n";
}

void task02() {
    cout << "Таблица умножения от 1 до " << TABLE_SIZE << "\n\n";

    cout << setfill(' ') << right << setw(TABLE_CELL) << "x" << " |";
    for (int j = 1; j <= TABLE_SIZE; ++j) {
        cout << setw(TABLE_CELL) << j;
    }
    cout << "\n";
    printTableSeparator();

    // Каждое произведение занимает ровно TABLE_CELL символов
    for (int i = 1; i <= TABLE_SIZE; ++i) {
        cout << setw(TABLE_CELL) << i << " |";
        for (int j = 1; j <= TABLE_SIZE; ++j) {
            cout << setw(TABLE_CELL) << i * j;
        }
        cout << "\n";
    }
    printTableSeparator();

    // Другой заполнитель: квадраты с ведущими нулями через setfill('0')
    cout << "\nКвадраты с ведущими нулями:\n";
    for (int i = 1; i <= TABLE_SIZE; ++i) {
        cout << setfill(' ') << setw(2) << i << " x " << setw(2) << i << " = "
             << setfill('0') << setw(3) << i * i << "\n";
    }
    cout << setfill(' ');
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task02();
    return 0;
}
