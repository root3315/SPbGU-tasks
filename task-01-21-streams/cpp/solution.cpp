#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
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

// Буквы хранятся как коды символов: в UTF-8 русская буква занимает два байта
const u32string VOWEL_LETTERS = U"аеёиоуыэюяaeiouy";
const u32string CONSONANT_LETTERS = U"бвгджзйклмнпрстфхцчшщbcdfghjklmnpqrstvwxz";

// Разбор UTF-8 в последовательность кодов символов
u32string decodeUtf8(const string& text) {
    u32string result;
    size_t i = 0;
    while (i < text.size()) {
        unsigned char lead = text[i++];
        int extra = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : 0;
        char32_t code = extra == 0 ? lead : (lead & (0x3F >> extra));
        for (int k = 0; k < extra && i < text.size(); ++k) {
            code = (code << 6) | (static_cast<unsigned char>(text[i++]) & 0x3F);
        }
        result += code;
    }
    return result;
}

char32_t toLowerLetter(char32_t ch) {
    if ((ch >= U'A' && ch <= U'Z') || (ch >= U'А' && ch <= U'Я')) {
        return ch + 32;
    }
    return ch == U'Ё' ? U'ё' : ch;
}

void task05() {
    string text;
    if (!readLine("Введите строку:\n", text)) {
        return;
    }

    u32string symbols = decodeUtf8(text);
    int words = 0, vowels = 0, consonants = 0;
    bool insideWord = false;
    for (char32_t ch : symbols) {
        // Слово — подряд идущие непробельные символы
        if (ch < 128 && isspace(static_cast<int>(ch))) {
            insideWord = false;
        } else if (!insideWord) {
            insideWord = true;
            ++words;
        }

        char32_t lower = toLowerLetter(ch);
        if (VOWEL_LETTERS.find(lower) != u32string::npos) {
            ++vowels;
        } else if (CONSONANT_LETTERS.find(lower) != u32string::npos) {
            ++consonants;
        }
    }

    cout << "\nСимволов:  " << symbols.size() << "\n";
    cout << "Слов:      " << words << "\n";
    cout << "Гласных:   " << vowels << "\n";
    cout << "Согласных: " << consonants << "\n";
}

const string LINES_FILE = "lines.txt";
const int LINES_COUNT = 5;

void task06() {
    ofstream outFile(LINES_FILE);
    if (!outFile) {
        cout << "Не удалось создать файл " << LINES_FILE << "\n";
        return;
    }

    cout << "Введите " << LINES_COUNT << " строк\n";
    string line;
    for (int i = 1; i <= LINES_COUNT; ++i) {
        if (!readLine("Строка " + to_string(i) + ": ", line)) {
            break;
        }
        outFile << line << '\n';
    }
    outFile.close();   // закрываем, чтобы данные точно оказались на диске

    ifstream inFile(LINES_FILE);
    if (!inFile) {
        cout << "Не удалось открыть файл " << LINES_FILE << "\n";
        return;
    }

    cout << "\nСодержимое файла " << LINES_FILE << ":\n";
    int number = 0;
    while (readFileLine(inFile, line)) {
        cout << right << setw(3) << ++number << ". " << line << "\n";
    }
}

void task07() {
    string fileName;
    if (!readFileName("Файл с числами", "numbers.txt", fileName)) {
        return;
    }
    ifstream inFile(fileName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << fileName << "\n";
        return;
    }

    long long sum = 0;   // long long, чтобы сумма не переполнилась
    int minValue = 0, maxValue = 0, count = 0;
    string word;
    // Оператор >> читает файл по словам, пропуская пробелы и переводы строк
    while (inFile >> word) {
        int value;
        if (!parseNumber(word, value)) {
            cout << "Пропущено не целое число: " << word << "\n";
            continue;
        }
        if (count == 0 || value < minValue) minValue = value;
        if (count == 0 || value > maxValue) maxValue = value;
        sum += value;
        ++count;
    }

    if (count == 0) {
        cout << "В файле нет целых чисел\n";
        return;
    }
    cout << "Чисел:    " << count << "\n";
    cout << "Сумма:    " << sum << "\n";
    cout << "Минимум:  " << minValue << "\n";
    cout << "Максимум: " << maxValue << "\n";
}

void task08() {
    string fileName;
    if (!readFileName("Файл", "text.txt", fileName)) {
        return;
    }
    // Двоичный режим: считаем байты файла как есть, без замены \r\n
    ifstream inFile(fileName, ios::binary);
    if (!inFile) {
        cout << "Не удалось открыть файл " << fileName << "\n";
        return;
    }

    long long lines = 0, words = 0, bytes = 0, chars = 0;
    bool insideWord = false;
    char ch;
    while (inFile.get(ch)) {
        unsigned char byte = static_cast<unsigned char>(ch);
        ++bytes;
        if ((byte & 0xC0) != 0x80) {
            ++chars;              // байт продолжения UTF-8 не начинает новый символ
        }
        if (ch == '\n') {
            ++lines;              // как в wc: строка — это перевод строки
        }
        if (isspace(byte)) {
            insideWord = false;
        } else if (!insideWord) {
            insideWord = true;
            ++words;
        }
    }

    cout << "Строк:    " << lines << "\n";
    cout << "Слов:     " << words << "\n";
    cout << "Символов: " << chars << "\n";
    cout << "Байт:     " << bytes << "\n";
    cout << "\nКак в wc:" << right << setw(8) << lines << setw(8) << words
         << setw(8) << bytes << " " << fileName << "\n";
}

void task09() {
    string inName, outName, keyword;
    if (!readFileName("Исходный файл", "input.txt", inName)) {
        return;
    }
    ifstream inFile(inName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << inName << "\n";
        return;
    }
    if (!readFileName("Новый файл", "filtered.txt", outName)) {
        return;
    }
    while (true) {
        if (!readLine("Ключевое слово: ", keyword)) {
            return;
        }
        keyword = trim(keyword);
        if (!keyword.empty()) {
            break;
        }
        cout << "Ошибка: ключевое слово не может быть пустым\n";
    }

    ofstream outFile(outName);
    if (!outFile) {
        cout << "Не удалось создать файл " << outName << "\n";
        return;
    }

    string line;
    int lineNumber = 0, found = 0;
    cout << "\nСтроки со словом \"" << keyword << "\":\n";
    while (readFileLine(inFile, line)) {
        ++lineNumber;
        if (line.find(keyword) != string::npos) {
            outFile << line << '\n';
            ++found;
            cout << right << setw(4) << lineNumber << ": " << line << "\n";
        }
    }
    cout << "Просмотрено строк: " << lineNumber << ", записано в " << outName << ": " << found << "\n";
}

bool isAsciiWordChar(unsigned char ch) {
    return ch < 0x80 && (isalnum(ch) || ch == '_');
}

// Первый байт русской буквы в UTF-8 — от 0xD0 до 0xD3
bool isCyrillicLead(unsigned char ch) {
    return ch >= 0xD0 && ch <= 0xD3;
}

// Стоит ли перед позицией pos буква, цифра или '_'
bool wordCharBefore(const string& line, size_t pos) {
    if (pos == 0) {
        return false;
    }
    unsigned char prev = line[pos - 1];
    if (prev < 0x80) {
        return isAsciiWordChar(prev);
    }
    return pos >= 2 && (prev & 0xC0) == 0x80 && isCyrillicLead(line[pos - 2]);
}

// Начинается ли с позиции pos буква, цифра или '_'
bool wordCharAt(const string& line, size_t pos) {
    if (pos >= line.size()) {
        return false;
    }
    unsigned char ch = line[pos];
    return ch < 0x80 ? isAsciiWordChar(ch) : isCyrillicLead(ch);
}

// Заменяет все вхождения слова целиком; возвращает число замен
int replaceWord(string& line, const string& from, const string& to) {
    int replaced = 0;
    size_t pos = line.find(from);
    while (pos != string::npos) {
        if (!wordCharBefore(line, pos) && !wordCharAt(line, pos + from.size())) {
            line.replace(pos, from.size(), to);
            ++replaced;
            pos = line.find(from, pos + to.size());
        } else {
            pos = line.find(from, pos + 1);   // это часть другого слова
        }
    }
    return replaced;
}

bool readWord(const string& prompt, string& word) {
    while (readLine(prompt, word)) {
        word = trim(word);
        if (!word.empty()) {
            return true;
        }
        cout << "Ошибка: слово не может быть пустым\n";
    }
    return false;
}

void task10() {
    string inName, outName, from, to;
    if (!readFileName("Исходный файл", "text.txt", inName)) {
        return;
    }
    ifstream inFile(inName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << inName << "\n";
        return;
    }
    if (!readFileName("Новый файл", "result.txt", outName) ||
        !readWord("Какое слово заменить: ", from) ||
        !readWord("На что заменить: ", to)) {
        return;
    }

    ofstream outFile(outName);
    if (!outFile) {
        cout << "Не удалось создать файл " << outName << "\n";
        return;
    }

    string line;
    int total = 0;
    while (readFileLine(inFile, line)) {
        total += replaceWord(line, from, to);
        outFile << line << '\n';
    }
    cout << "\nЗамен: " << total << ", результат записан в " << outName << "\n";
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

const int STUDENTS_COUNT = 5;

void task12() {
    Student students[STUDENTS_COUNT];
    for (int i = 0; i < STUDENTS_COUNT; ++i) {
        cout << "Студент " << i + 1 << "\n";
        if (!readStudent(students[i])) {
            return;
        }
    }

    // ios::binary — байты пишутся без преобразований
    ofstream outFile(STUDENTS_FILE, ios::binary);
    if (!outFile) {
        cout << "Не удалось создать файл " << STUDENTS_FILE << "\n";
        return;
    }
    // Весь массив — одним вызовом write()
    outFile.write(reinterpret_cast<const char*>(students), sizeof(students));
    if (!outFile) {
        cout << "Ошибка записи в файл\n";
        return;
    }
    cout << "\nЗаписано " << STUDENTS_COUNT << " записей в " << STUDENTS_FILE
         << " (" << sizeof(Student) << " байт каждая, всего " << sizeof(students) << " байт)\n";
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

const string INTS_FILE = "numbers.dat";

bool createIntsFile() {
    ofstream outFile(INTS_FILE, ios::binary);
    for (int i = 1; i <= 10; ++i) {
        int value = i * 10;
        outFile.write(reinterpret_cast<const char*>(&value), sizeof(int));
    }
    return static_cast<bool>(outFile);
}

void printInts(const string& title, const vector<int>& numbers) {
    cout << title;
    for (int number : numbers) {
        cout << " " << number;
    }
    cout << "\n";
}

void task16() {
    if (!ifstream(INTS_FILE, ios::binary)) {
        cout << "Файла " << INTS_FILE << " нет, создаётся пример: 10 20 ... 100\n";
        if (!createIntsFile()) {
            cout << "Не удалось создать файл\n";
            return;
        }
    }
    fstream file(INTS_FILE, ios::in | ios::out | ios::binary);
    if (!file) {
        cout << "Не удалось открыть файл " << INTS_FILE << "\n";
        return;
    }

    // Размер файла: переходим в конец (seekg) и спрашиваем позицию (tellg)
    file.seekg(0, ios::end);
    long long size = static_cast<long long>(file.tellg());
    long long count = size / static_cast<long long>(sizeof(int));
    cout << "Размер файла: " << size << " байт, чисел: " << count << "\n";
    if (count == 0) {
        return;
    }

    // Читаем с конца: перед каждым числом переходим seekg на его позицию
    vector<int> reversed;
    for (long long i = count - 1; i >= 0; --i) {
        int value;
        file.seekg(i * static_cast<long long>(sizeof(int)), ios::beg);
        file.read(reinterpret_cast<char*>(&value), sizeof(int));
        reversed.push_back(value);
    }
    printInts("Было: ", vector<int>(reversed.rbegin(), reversed.rend()));

    // Зеркальная запись: с начала файла пишем числа в обратном порядке
    file.seekp(0, ios::beg);
    file.write(reinterpret_cast<const char*>(reversed.data()), count * static_cast<long long>(sizeof(int)));
    file.flush();

    vector<int> check(count);
    file.seekg(0, ios::beg);
    file.read(reinterpret_cast<char*>(check.data()), count * static_cast<long long>(sizeof(int)));
    printInts("Стало:", check);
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

// Делит строку на токены по разделителю с помощью stringstream
vector<string> splitTokens(const string& line, char delimiter) {
    vector<string> tokens;
    stringstream ss(line);
    string token;
    while (getline(ss, token, delimiter)) {
        tokens.push_back(trim(token));
    }
    return tokens;
}

// Принимает строку "Имя;Возраст;Город" и выводит поля по отдельности
void printPersonRecord(const string& line) {
    vector<string> tokens = splitTokens(line, ';');
    if (tokens.size() != 3) {
        cout << "Ошибка: нужно 3 поля, найдено " << tokens.size() << "\n";
        return;
    }
    int age;
    if (!parseNumber(tokens[1], age) || age < 0 || age > 150) {
        cout << "Ошибка: возраст \"" << tokens[1] << "\" не число от 0 до 150\n";
        return;
    }
    cout << "  Имя:     " << tokens[0] << "\n";
    cout << "  Возраст: " << age << "\n";
    cout << "  Город:   " << tokens[2] << "\n";
}

void task18() {
    cout << "Строки вида Имя;Возраст;Город, пустая строка — конец\n";
    string line;
    while (readLine("> ", line) && !trim(line).empty()) {
        printPersonRecord(line);
    }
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

// Октет: от 1 до 3 цифр, без ведущих нулей, не больше 255
bool checkOctet(const string& octet, string& reason) {
    if (octet.empty() || octet.size() > 3) {
        reason = "часть \"" + octet + "\" должна содержать от 1 до 3 цифр";
        return false;
    }
    for (char ch : octet) {
        if (!isdigit(static_cast<unsigned char>(ch))) {
            reason = "часть \"" + octet + "\" содержит не цифру";
            return false;
        }
    }
    if (octet.size() > 1 && octet[0] == '0') {
        reason = "часть \"" + octet + "\" начинается с нуля";
        return false;
    }
    if (stoi(octet) > 255) {
        reason = "часть " + octet + " больше 255";
        return false;
    }
    return true;
}

bool checkIp(const string& ip, string& reason) {
    // Ровно три точки: так отсекаются и "1.2.3", и "1.2.3.4."
    if (count(ip.begin(), ip.end(), '.') != 3) {
        reason = "нужно 4 числа через точку";
        return false;
    }
    stringstream ss(ip);
    string octet;
    while (getline(ss, octet, '.')) {
        if (!checkOctet(octet, reason)) {
            return false;
        }
    }
    return true;
}

void printIpCheck(const string& ip) {
    string reason;
    cout << left << setw(cellWidth(ip, 18)) << ip;
    if (checkIp(ip, reason)) {
        cout << "корректный\n";
    } else {
        cout << "ошибка: " << reason << "\n";
    }
}

void task20() {
    cout << "Примеры:\n";
    const vector<string> examples{"192.168.1.1", "0.0.0.0", "255.255.255.255", "256.1.1.1",
                                  "192.168.1", "192.168.01.1", "10.0.0.a", "1.2.3.4."};
    for (const string& ip : examples) {
        printIpCheck(ip);
    }

    cout << "\nСвои адреса, пустая строка — конец\n";
    string line;
    while (readLine("> ", line) && !trim(line).empty()) {
        printIpCheck(trim(line));
    }
}

struct Product {
    string article;
    string name;
    double price;
    int quantity;
};

// Разбор строки "артикул;название;цена;количество" через istringstream
bool parseProduct(const string& line, Product& product) {
    istringstream iss(line);
    string priceText, quantityText;
    if (!getline(iss, product.article, ';') || !getline(iss, product.name, ';') ||
        !getline(iss, priceText, ';') || !getline(iss, quantityText)) {
        return false;
    }
    product.article = trim(product.article);
    product.name = trim(product.name);
    return !product.article.empty() && parseNumber(priceText, product.price) &&
           parseNumber(quantityText, product.quantity) && product.price >= 0 && product.quantity >= 0;
}

void task21() {
    string inName, outName;
    if (!readFileName("База товаров", "products.txt", inName)) {
        return;
    }
    ifstream inFile(inName);
    if (!inFile) {
        cout << "Не удалось открыть файл " << inName << "\n";
        return;
    }

    vector<Product> products;
    string line;
    int lineNumber = 0;
    while (readFileLine(inFile, line)) {
        ++lineNumber;
        Product product;
        if (parseProduct(line, product)) {
            products.push_back(product);
        } else if (!trim(line).empty()) {
            cout << "Строка " << lineNumber << " пропущена: " << line << "\n";
        }
    }
    cout << "Загружено товаров: " << products.size() << "\n";
    if (products.empty()) {
        return;
    }

    double threshold;
    if (!readDouble("Пороговая цена: ", 0, 1e9, threshold) ||
        !readFileName("Файл отчёта", "filtered_report.txt", outName)) {
        return;
    }

    // Отчёт сначала собирается в памяти строковым потоком
    ostringstream report;
    const string doubleLine(80, '='), singleLine(80, '-');
    int found = 0;
    double totalValue = 0;
    report << fixed << setprecision(2);
    report << doubleLine << "\nТОВАРЫ ДОРОЖЕ " << threshold << "\n" << doubleLine << "\n";
    report << left << setw(cellWidth("Артикул", 12)) << "Артикул" << setw(cellWidth("Наименование", 30)) << "Наименование"
           << right << setw(cellWidth("Цена", 12)) << "Цена"
           << setw(cellWidth("Кол-во", 10)) << "Кол-во"
           << setw(cellWidth("Сумма", 16)) << "Сумма" << "\n" << singleLine << "\n";
    for (const Product& p : products) {
        if (p.price <= threshold) {
            continue;
        }
        double value = p.price * p.quantity;
        totalValue += value;
        ++found;
        report << left << setw(cellWidth(p.article, 12)) << p.article
               << setw(cellWidth(p.name, 30)) << p.name
               << right << setw(12) << p.price << setw(10) << p.quantity << setw(16) << value << "\n";
    }
    report << singleLine << "\n";
    if (found == 0) {
        report << "Таких товаров нет\n";
    } else {
        report << "Найдено позиций: " << found << "\nОбщая стоимость: " << totalValue << "\n";
    }
    report << doubleLine << "\n";

    ofstream outFile(outName);
    if (!outFile) {
        cout << "Не удалось создать файл " << outName << "\n";
        return;
    }
    outFile << report.str();
    cout << "\nОтчёт записан в " << outName << ":\n\n" << report.str();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    ios defaultFormat(nullptr);
    defaultFormat.copyfmt(cout);  // исходные настройки вывода

    while (true) {
        cout << "\n=============================================\n";
        cout << " 1. Табличный вывод личных данных\n";
        cout << " 2. Форматированная таблица умножения\n";
        cout << " 3. Точность вещественных чисел\n";
        cout << " 4. Обработка сбоев ввода\n";
        cout << " 5. Анализ строки с пробелами\n";
        cout << " 6. Построчная запись и чтение\n";
        cout << " 7. Статистика числового файла\n";
        cout << " 8. Аналог утилиты wc\n";
        cout << " 9. Фильтрация строк по ключевому слову\n";
        cout << "10. Замена слов в файле\n";
        cout << "11. Парсинг табличных данных\n";
        cout << "12. Сохранение структуры в бинарный файл\n";
        cout << "13. Чтение бинарных данных\n";
        cout << "14. Добавление записи в бинарный файл\n";
        cout << "15. Произвольный доступ к записям\n";
        cout << "16. Инверсия числовых данных\n";
        cout << "17. Суммирование чисел из строки\n";
        cout << "18. Разбор CSV-строки\n";
        cout << "19. Формирование отчёта через ostringstream\n";
        cout << "20. Валидация IP-адреса\n";
        cout << "21. Мини-система учёта товаров\n";
        cout << " 0. Выход\n";
        cout << "=============================================\n";

        string line;
        if (!readLine("Номер задачи -> ", line)) {
            break;  // ввод закрыт: просто завершаем программу
        }
        int choice;
        if (!parseNumber(line, choice) || choice < 0 || choice > 21) {
            cout << "Нет такой задачи\n";
            continue;
        }
        if (choice == 0) {
            break;
        }

        cout << "\n";
        switch (choice) {
            case 1: task01(); break;
            case 2: task02(); break;
            case 3: task03(); break;
            case 4: task04(); break;
            case 5: task05(); break;
            case 6: task06(); break;
            case 7: task07(); break;
            case 8: task08(); break;
            case 9: task09(); break;
            case 10: task10(); break;
            case 11: task11(); break;
            case 12: task12(); break;
            case 13: task13(); break;
            case 14: task14(); break;
            case 15: task15(); break;
            case 16: task16(); break;
            case 17: task17(); break;
            case 18: task18(); break;
            case 19: task19(); break;
            case 20: task20(); break;
            case 21: task21(); break;
        }
        cout.copyfmt(defaultFormat);  // задача могла включить fixed, setfill и т.п.
    }
    return 0;
}
