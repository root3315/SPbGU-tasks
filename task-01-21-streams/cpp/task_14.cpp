#include <algorithm>
#include <cstring>
#include <fstream>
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

// Копирует фамилию в массив фиксированной длины (хвост уже заполнен нулями)
void setSurname(Student& student, const string& surname) {
    memcpy(student.surname, surname.c_str(), min(surname.size(), size_t(SURNAME_SIZE - 1)));
}

// Ввод одной записи с клавиатуры; false — ввод закрыт
bool readStudent(Student& student) {
    const size_t maxLength = 19;   // 19 русских букв = 38 байт, плюс '\0'
    // Обнуляем всю структуру вместе с байтами выравнивания, чтобы в файл не попал мусор
    memset(&student, 0, sizeof(Student));
    string surname;
    while (true) {
        if (!readLine("  Фамилия: ", surname)) {
            return false;
        }
        surname = trim(surname);
        if (!surname.empty() && utf8Length(surname) <= maxLength && surname.size() < size_t(SURNAME_SIZE)) {
            break;
        }
        cout << "Ошибка: фамилия должна содержать от 1 до " << maxLength << " символов\n";
    }
    setSurname(student, surname);
    return readInt("  Номер группы: ", 1, 999999, student.group) &&
           readDouble("  Средний балл: ", 0, 5, student.avgScore);
}

// Записей в файле = размер файла / размер одной структуры
long long countStudentRecords() {
    ifstream inFile(STUDENTS_FILE, ios::binary | ios::ate);   // ate — сразу в конец
    if (!inFile) {
        return 0;
    }
    return static_cast<long long>(inFile.tellg()) / static_cast<long long>(sizeof(Student));
}

void task14() {
    cout << "Записей в файле: " << countStudentRecords() << "\n";
    cout << "Новый студент\n";
    Student student;
    if (!readStudent(student)) {
        return;
    }

    // ios::app — запись всегда уходит в конец, старые данные не трогаются
    ofstream outFile(STUDENTS_FILE, ios::app | ios::binary);
    if (!outFile) {
        cout << "Не удалось открыть файл " << STUDENTS_FILE << "\n";
        return;
    }
    outFile.write(reinterpret_cast<const char*>(&student), sizeof(Student));
    outFile.close();
    if (!outFile) {
        cout << "Ошибка записи в файл\n";
        return;
    }
    cout << "\nЗапись добавлена, теперь записей: " << countStudentRecords() << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task14();
    return 0;
}
