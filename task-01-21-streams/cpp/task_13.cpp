#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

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

const int SURNAME_SIZE = 40;              // байт под фамилию вместе с '\0'
const string STUDENTS_FILE = "students.dat";

// Структура без std::string: все данные лежат внутри неё,
// поэтому её можно записать в файл одним блоком байт.
// Размер — 56 байт (40 + 4 + 4 байта выравнивания + 8).
struct Student {
    char surname[SURNAME_SIZE];
    int group;
    double avgScore;
};

void printStudentHeader() {
    cout << left << setw(cellWidth("№", 4)) << "№"
         << setw(cellWidth("Фамилия", 20)) << "Фамилия"
         << right << setw(cellWidth("Группа", 8)) << "Группа"
         << setw(cellWidth("Балл", 8)) << "Балл" << "\n";
    cout << string(40, '-') << "\n";
}

void printStudentRow(long long number, const Student& student) {
    string surname(student.surname, strnlen(student.surname, SURNAME_SIZE));
    cout << left << setw(4) << number
         << setw(cellWidth(surname, 20)) << surname
         << right << setw(8) << student.group
         << setw(8) << fixed << setprecision(2) << student.avgScore << "\n";
}

void task13() {
    ifstream inFile(STUDENTS_FILE, ios::binary);
    if (!inFile) {
        cout << "Не удалось открыть файл " << STUDENTS_FILE << " (сначала запустите задачу 12)\n";
        return;
    }

    printStudentHeader();
    Student student;
    long long count = 0;
    // read() читает ровно sizeof(Student) байт; цикл идёт, пока запись прочитана целиком
    while (inFile.read(reinterpret_cast<char*>(&student), sizeof(Student))) {
        student.surname[SURNAME_SIZE - 1] = '\0';   // защита от испорченной строки
        printStudentRow(++count, student);
    }
    if (inFile.gcount() != 0) {
        cout << "В конце файла " << inFile.gcount() << " лишних байт\n";
    }
    cout << "Прочитано записей: " << count << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task13();
    return 0;
}
