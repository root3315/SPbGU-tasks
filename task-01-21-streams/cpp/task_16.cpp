#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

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

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task16();
    return 0;
}
