#include <cstring>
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

// Чтение записи номер index (с нуля): seekg ставит позицию чтения
bool readStudentAt(fstream& file, long long index, Student& student) {
    file.seekg(index * static_cast<long long>(sizeof(Student)), ios::beg);
    file.read(reinterpret_cast<char*>(&student), sizeof(Student));
    student.surname[SURNAME_SIZE - 1] = '\0';
    return static_cast<bool>(file);
}

// Перезапись на то же место: seekp ставит позицию записи
bool writeStudentAt(fstream& file, long long index, const Student& student) {
    file.seekp(index * static_cast<long long>(sizeof(Student)), ios::beg);
    file.write(reinterpret_cast<const char*>(&student), sizeof(Student));
    file.flush();
    return static_cast<bool>(file);
}

void task15() {
    // in | out без trunc: файл открыт для чтения и записи и не очищается
    fstream file(STUDENTS_FILE, ios::in | ios::out | ios::binary);
    if (!file) {
        cout << "Не удалось открыть файл " << STUDENTS_FILE << " (сначала запустите задачу 12)\n";
        return;
    }
    file.seekg(0, ios::end);
    long long count = static_cast<long long>(file.tellg()) / static_cast<long long>(sizeof(Student));
    if (count == 0) {
        cout << "В файле нет записей\n";
        return;
    }
    cout << "Записей в файле: " << count << "\n";

    int number;
    if (!readInt("Номер записи: ", 1, static_cast<int>(count), number)) {
        return;
    }
    long long index = number - 1;

    Student student;
    if (!readStudentAt(file, index, student)) {
        cout << "Ошибка чтения\n";
        return;
    }
    cout << "\nЗапись " << number << " (смещение " << index * static_cast<long long>(sizeof(Student)) << " байт):\n";
    printStudentHeader();
    printStudentRow(number, student);

    cout << "\n";
    if (!readDouble("Новый средний балл: ", 0, 5, student.avgScore)) {
        return;
    }
    if (!writeStudentAt(file, index, student)) {
        cout << "Ошибка записи\n";
        return;
    }

    Student check;   // контрольное чтение той же позиции
    readStudentAt(file, index, check);
    cout << "\nПосле изменения:\n";
    printStudentHeader();
    printStudentRow(number, check);
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task15();
    return 0;
}
