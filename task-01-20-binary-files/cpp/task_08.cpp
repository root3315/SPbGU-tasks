#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

const string LINE(56, '=');
const int MAX_RECORDS = 20;

// Дата и время хранятся числами: так структуру можно записать в файл одним блоком байт
struct Date {
    int day;
    int month;
    int year;
};

void printTitle(const string& title) {
    cout << LINE << '\n' << title << '\n' << LINE << '\n';
}

string trim(const string& text) {
    const string spaces = " \t\r\n";
    size_t begin = text.find_first_not_of(spaces);
    if (begin == string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(spaces);
    return text.substr(begin, end - begin + 1);
}

// Показывает подсказку и читает строку; если ввод закрыт, завершает программу
string readText(const string& prompt) {
    cout << prompt;
    string text;
    if (!getline(cin, text)) {
        cout << '\n';
        exit(0);
    }
    return trim(text);
}

bool isNumber(const string& text) {
    if (text.empty() || text.size() > 9) {
        return false;
    }
    for (char symbol : text) {
        if (symbol < '0' || symbol > '9') {
            return false;
        }
    }
    return true;
}

vector<string> split(const string& text, char separator) {
    vector<string> parts{""};
    for (char symbol : text) {
        if (symbol == separator) {
            parts.push_back("");
        } else {
            parts.back() += symbol;
        }
    }
    return parts;
}

// Делит строку на count целых неотрицательных чисел; false, если не получилось
bool parseParts(const string& text, char separator, size_t count, vector<int>& numbers) {
    vector<string> parts = split(text, separator);
    if (parts.size() != count) {
        return false;
    }
    numbers.clear();
    for (const auto& part : parts) {
        if (!isNumber(part)) {
            return false;
        }
        numbers.push_back(stoi(part));
    }
    return true;
}

int daysInMonth(int year, int month) {
    const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return (month == 2 && leap) ? 29 : days[month - 1];
}

bool parseDate(const string& text, Date& date) {
    vector<int> parts;
    if (!parseParts(text, '.', 3, parts)) {
        return false;
    }
    int day = parts[0], month = parts[1], year = parts[2];
    if (year < 1900 || year > 2100 || month < 1 || month > 12) {
        return false;
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        return false;
    }
    date = {day, month, year};
    return true;
}

// Число символов в строке UTF-8: байты продолжения (10xxxxxx) не считаются
size_t utf8Length(const string& text) {
    size_t count = 0;
    for (unsigned char symbol : text) {
        if ((symbol & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

// Строчные буквы для латиницы и кириллицы в UTF-8
string lowerText(const string& text) {
    string result = text;
    for (size_t i = 0; i < result.size(); ++i) {
        unsigned char symbol = result[i];
        if (symbol >= 'A' && symbol <= 'Z') {
            result[i] = static_cast<char>(symbol - 'A' + 'a');
        } else if (symbol == 0xD0 && i + 1 < result.size()) {
            unsigned char next = result[i + 1];
            if (next >= 0x90 && next <= 0x9F) {  // А-П
                result[i + 1] = static_cast<char>(next + 0x20);
            } else if (next >= 0xA0 && next <= 0xAF) {  // Р-Я
                result[i] = static_cast<char>(0xD1);
                result[i + 1] = static_cast<char>(next - 0x20);
            } else if (next == 0x81) {  // Ё
                result[i] = static_cast<char>(0xD1);
                result[i + 1] = static_cast<char>(0x91);
            }
            ++i;
        }
    }
    return result;
}

// Копирует строку в массив фиксированной длины (хвост массива уже заполнен нулями)
void setText(char* destination, size_t size, const string& text) {
    memcpy(destination, text.c_str(), min(text.size(), size - 1));
}

int readInt(const string& prompt, int low, int high) {
    while (true) {
        string text = readText(prompt);
        if (isNumber(text) && stoi(text) >= low && stoi(text) <= high) {
            return stoi(text);
        }
        cout << "Ошибка: нужно целое число от " << low << " до " << high << '\n';
    }
}

string fieldPrompt(const string& label) {
    return "  " + label + ": ";
}

void readIntField(const string& label, int low, int high, int& value) {
    value = readInt(fieldPrompt(label), low, high);
}

// Запрашивает строку и кладёт её в массив char[size]
void readTextField(const string& label, char* destination, size_t size) {
    size_t maxChars = (size - 1) / 2;  // русская буква занимает 2 байта
    while (true) {
        string text = readText(fieldPrompt(label));
        size_t length = utf8Length(text);
        if (length > 0 && length <= maxChars && text.size() < size) {
            setText(destination, size, text);
            return;
        }
        cout << "Ошибка: нужно от 1 до " << maxChars << " символов\n";
    }
}

// Запрашивает одно из допустимых значений и кладёт его в массив char[size]
void readChoiceField(const string& label, const vector<string>& choices, char* destination,
                     size_t size) {
    string hint, list;
    for (const auto& choice : choices) {
        hint += (hint.empty() ? "" : "/") + choice;
        list += (list.empty() ? "" : ", ") + choice;
    }
    while (true) {
        string text = lowerText(readText(fieldPrompt(label + " (" + hint + ")")));
        if (find(choices.begin(), choices.end(), text) != choices.end()) {
            setText(destination, size, text);
            return;
        }
        cout << "Ошибка: нужно одно из значений: " << list << '\n';
    }
}

void readDateField(const string& label, Date& date) {
    while (!parseDate(readText(fieldPrompt(label)), date)) {
        cout << "Ошибка: нужна дата в виде ДД.ММ.ГГГГ, год от 1900 до 2100\n";
    }
}

string padded(int value, int width) {
    ostringstream out;
    out << setfill('0') << setw(width) << value;
    return out.str();
}

string formatDate(const Date& date) {
    return padded(date.day, 2) + '.' + padded(date.month, 2) + '.' + padded(date.year, 4);
}

// Ячейка таблицы, дополненная пробелами до ширины в символах (а не байтах)
string cell(const string& text, size_t width) {
    return text + string(width - utf8Length(text), ' ');
}

string trimRight(const string& text) {
    size_t end = text.find_last_not_of(' ');
    return end == string::npos ? "" : text.substr(0, end + 1);
}

void printRow(const vector<string>& row, const vector<size_t>& widths) {
    string line;
    for (size_t column = 0; column < row.size(); ++column) {
        line += (column > 0 ? "  " : "") + cell(row[column], widths[column]);
    }
    cout << trimRight(line) << '\n';
}

// Таблица с номерами строк; ширина столбцов подбирается по содержимому
void printTable(const vector<string>& headers, const vector<vector<string>>& rows) {
    vector<vector<string>> table{{"№"}};
    table[0].insert(table[0].end(), headers.begin(), headers.end());
    for (size_t i = 0; i < rows.size(); ++i) {
        table.push_back({to_string(i + 1)});
        table.back().insert(table.back().end(), rows[i].begin(), rows[i].end());
    }
    vector<size_t> widths(table[0].size(), 0);
    for (const auto& row : table) {
        for (size_t column = 0; column < row.size(); ++column) {
            widths[column] = max(widths[column], utf8Length(row[column]));
        }
    }
    size_t total = 2 * (widths.size() - 1);
    for (size_t width : widths) {
        total += width;
    }
    printRow(table[0], widths);
    cout << string(total, '-') << '\n';
    for (size_t i = 1; i < table.size(); ++i) {
        printRow(table[i], widths);
    }
}

template <typename T>
vector<vector<string>> toRows(const vector<T>& records, vector<string> (*toRow)(const T&)) {
    vector<vector<string>> rows;
    for (const auto& record : records) {
        rows.push_back(toRow(record));
    }
    return rows;
}

template <typename T>
bool writeRecords(const string& fileName, const vector<T>& records) {
    ofstream file(fileName, ios::binary);  // ios::binary — байты без преобразований
    if (!file) {
        cout << "Не удалось создать файл " << fileName << '\n';
        return false;
    }
    file.write(reinterpret_cast<const char*>(records.data()), records.size() * sizeof(T));
    if (!file) {
        cout << "Ошибка записи в файл " << fileName << '\n';
        return false;
    }
    return true;
}

template <typename T>
bool readRecords(const string& fileName, vector<T>& records) {
    ifstream file(fileName, ios::binary);
    if (!file) {
        cout << "Не удалось открыть файл " << fileName << '\n';
        return false;
    }
    records.clear();
    T record;
    while (file.read(reinterpret_cast<char*>(&record), sizeof(T))) {
        records.push_back(record);
    }
    return true;
}

// Создаёт бинарный файл варианта (пример или ввод с клавиатуры) и читает записи из него
template <typename T>
bool prepare(int variant, const string& title, const vector<string>& headers,
             const vector<T>& sample, void (*readRecord)(T&),
             vector<string> (*toRow)(const T&), vector<T>& records) {
    printTitle("Вариант " + to_string(variant) + ". " + title);
    int count = readInt("Сколько записей ввести (0 — записать пример): ", 0, MAX_RECORDS);
    records = sample;
    if (count > 0) {
        records.assign(count, T{});
        for (int i = 0; i < count; ++i) {
            cout << "Запись " << i + 1 << '\n';
            readRecord(records[i]);
        }
    }

    string fileName = "variant_" + padded(variant, 2) + ".dat";
    if (!writeRecords(fileName, records)) {
        return false;
    }
    cout << "\nЗаписано в " << fileName << ": " << records.size() << " (по " << sizeof(T)
         << " байт)\n";
    if (!readRecords(fileName, records)) {
        return false;
    }
    cout << "Прочитано из файла: " << records.size() << "\n\n";
    printTable(headers, toRows(records, toRow));
    cout << '\n';
    return true;
}

// Новая запись с нулями во всех байтах, включая выравнивание: в файл не попадёт мусор
template <typename T>
T emptyRecord() {
    T record;
    memset(&record, 0, sizeof(T));
    return record;
}

// Вариант 8
struct Player {
    char surname[32];
    char role[32];
    int age;
    int games;
    Date gameDate;
    int goals;
};

const vector<string> PLAYERS_HEADERS{"Фамилия", "Амплуа", "Возраст", "Игр в сезоне", "Дата игры",
                                     "Голов"};
const vector<string> ROLES{"вратарь", "защитник", "полузащитник", "нападающий"};

Player makePlayer(const string& surname, const string& role, int age, int games, Date gameDate,
                  int goals) {
    Player player = emptyRecord<Player>();
    setText(player.surname, sizeof(player.surname), surname);
    setText(player.role, sizeof(player.role), role);
    player.age = age;
    player.games = games;
    player.gameDate = gameDate;
    player.goals = goals;
    return player;
}

void readPlayer(Player& player) {
    player = emptyRecord<Player>();
    readTextField(PLAYERS_HEADERS[0], player.surname, sizeof(player.surname));
    readChoiceField(PLAYERS_HEADERS[1], ROLES, player.role, sizeof(player.role));
    readIntField(PLAYERS_HEADERS[2], 14, 60, player.age);
    readIntField(PLAYERS_HEADERS[3], 0, 200, player.games);
    readDateField(PLAYERS_HEADERS[4], player.gameDate);
    readIntField(PLAYERS_HEADERS[5], 0, 50, player.goals);
}

vector<string> playerRow(const Player& player) {
    return {player.surname,          player.role,
            to_string(player.age),   to_string(player.games),
            formatDate(player.gameDate), to_string(player.goals)};
}

// Ключ для сравнения дат: ГГГГММДД
int dateKey(const Date& date) {
    return date.year * 10000 + date.month * 100 + date.day;
}

void task08() {
    vector<Player> sample{
        makePlayer("Смирнов", "нападающий", 27, 18, {1, 3, 2026}, 3),
        makePlayer("Смирнов", "нападающий", 27, 18, {8, 3, 2026}, 1),
        makePlayer("Смирнов", "нападающий", 27, 18, {15, 3, 2026}, 0),
        makePlayer("Смирнов", "нападающий", 27, 18, {22, 3, 2026}, 1),
        makePlayer("Смирнов", "нападающий", 27, 18, {29, 3, 2026}, 1),
        makePlayer("Смирнов", "нападающий", 27, 18, {5, 4, 2026}, 0),
        makePlayer("Козлов", "нападающий", 24, 15, {1, 3, 2026}, 0),
        makePlayer("Козлов", "нападающий", 24, 15, {8, 3, 2026}, 1),
        makePlayer("Козлов", "нападающий", 24, 15, {22, 3, 2026}, 2),
        makePlayer("Козлов", "нападающий", 24, 15, {5, 4, 2026}, 1),
        makePlayer("Попов", "полузащитник", 29, 20, {15, 3, 2026}, 3)};
    vector<Player> records;
    if (!prepare(8, "Лучший нападающий", PLAYERS_HEADERS, sample, readPlayer, playerRow,
                 records)) {
        return;
    }

    vector<Date> games;  // все даты игр без повторов, по возрастанию
    bool hasForwards = false;
    for (const auto& player : records) {
        hasForwards = hasForwards || string(player.role) == "нападающий";
        bool known = false;
        for (const auto& day : games) {
            known = known || dateKey(day) == dateKey(player.gameDate);
        }
        if (!known) {
            games.push_back(player.gameDate);
        }
    }
    if (!hasForwards) {
        cout << "Нападающих в файле нет\n";
        return;
    }
    sort(games.begin(), games.end(),
         [](const Date& first, const Date& second) { return dateKey(first) < dateKey(second); });
    if (games.size() > 5) {
        games.erase(games.begin(), games.end() - 5);
    }
    int firstKey = dateKey(games.front());

    cout << "Последние игры клуба: ";
    for (size_t i = 0; i < games.size(); ++i) {
        cout << (i > 0 ? ", " : "") << formatDate(games[i]);
    }
    cout << '\n';

    vector<string> names;  // нападающие в порядке появления в файле
    vector<int> goals;
    for (const auto& player : records) {
        if (string(player.role) != "нападающий") {
            continue;
        }
        size_t index = find(names.begin(), names.end(), player.surname) - names.begin();
        if (index == names.size()) {
            names.push_back(player.surname);
            goals.push_back(0);
        }
        if (dateKey(player.gameDate) >= firstKey) {
            goals[index] += player.goals;
        }
    }
    cout << "Голы нападающих за эти игры:\n";
    for (size_t i = 0; i < names.size(); ++i) {
        cout << "  " << names[i] << ": " << goals[i] << '\n';
    }
    int best = *max_element(goals.begin(), goals.end());
    string leaders;
    for (size_t i = 0; i < names.size(); ++i) {
        if (goals[i] == best) {
            leaders += (leaders.empty() ? "" : ", ") + names[i];
        }
    }
    cout << "Лучший нападающий: " << leaders << " (голов: " << best << ")\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task08();
    return 0;
}
