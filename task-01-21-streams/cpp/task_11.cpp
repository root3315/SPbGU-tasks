#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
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

// getline для файлов: убирает '\r', если файл сохранён с концами строк Windows
bool readFileLine(istream& in, string& line) {
    if (!getline(in, line)) {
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

struct StudentScore {
    string surname;
    string group;
    double score;
};

struct GroupTotal {
    double sum = 0;
    int count = 0;
};

// Разбор строки "Фамилия,Группа,Балл" через istringstream
bool parseStudentScore(const string& line, StudentScore& student) {
    istringstream iss(line);
    string scoreText;
    if (!getline(iss, student.surname, ',') || !getline(iss, student.group, ',') ||
        !getline(iss, scoreText)) {
        return false;
    }
    student.surname = trim(student.surname);
    student.group = trim(student.group);
    return !student.surname.empty() && !student.group.empty() &&
           parseNumber(scoreText, student.score);
}

void task11() {
    string fileName;
    if (!readFileName("Файл со студентами", "students.txt", fileName)) {
        return;
    }
    ifstream inFile(fileName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << fileName << "\n";
        return;
    }

    vector<StudentScore> students;
    map<string, GroupTotal> groups;   // map хранит группы по порядку
    string line;
    int lineNumber = 0;
    while (readFileLine(inFile, line)) {
        ++lineNumber;
        StudentScore student;
        if (parseStudentScore(line, student)) {
            students.push_back(student);
            groups[student.group].sum += student.score;
            groups[student.group].count++;
        } else if (!trim(line).empty()) {
            cout << "Строка " << lineNumber << " пропущена: " << line << "\n";
        }
    }
    if (students.empty()) {
        cout << "В файле нет записей\n";
        return;
    }

    cout << fixed << setprecision(2);
    cout << string(42, '-') << "\n";
    cout << left << setw(cellWidth("№", 4)) << "№"
         << setw(cellWidth("Фамилия", 20)) << "Фамилия"
         << setw(cellWidth("Группа", 10)) << "Группа"
         << right << setw(cellWidth("Балл", 8)) << "Балл" << "\n";
    cout << string(42, '-') << "\n";

    double total = 0;
    for (size_t i = 0; i < students.size(); ++i) {
        const StudentScore& s = students[i];
        cout << left << setw(4) << i + 1
             << setw(cellWidth(s.surname, 20)) << s.surname
             << setw(cellWidth(s.group, 10)) << s.group
             << right << setw(8) << s.score << "\n";
        total += s.score;
    }
    cout << string(42, '-') << "\n\n";

    cout << left << setw(cellWidth("Группа", 14)) << "Группа"
         << right << setw(cellWidth("Студентов", 10)) << "Студентов"
         << setw(cellWidth("Средний балл", 16)) << "Средний балл" << "\n";
    for (const auto& entry : groups) {
        cout << left << setw(cellWidth(entry.first, 14)) << entry.first
             << right << setw(10) << entry.second.count
             << setw(16) << entry.second.sum / entry.second.count << "\n";
    }
    cout << left << setw(cellWidth("Все", 14)) << "Все"
         << right << setw(10) << students.size()
         << setw(16) << total / students.size() << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task11();
    return 0;
}
