#include <atomic>
#include <coroutine>
#include <exception>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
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

// Целое число из диапазона; пустой ввод — значение по умолчанию
bool readIntOr(const string& prompt, int defaultValue, int minValue, int maxValue, int& value) {
    string line;
    while (readLine(prompt + " (Enter — " + to_string(defaultValue) + "): ", line)) {
        if (trim(line).empty()) {
            value = defaultValue;
            return true;
        }
        if (parseNumber(line, value) && value >= minValue && value <= maxValue) {
            return true;
        }
        cout << "Ошибка: нужно целое число от " << minValue << " до " << maxValue << "\n";
    }
    return false;
}

// Строка; пустой ввод — текст по умолчанию
bool readTextOr(const string& prompt, const string& defaultText, string& text) {
    if (!readLine(prompt + " (Enter — " + defaultText + "): ", text)) {
        return false;
    }
    text = trim(text);
    if (text.empty()) {
        text = defaultText;
    }
    return true;
}

// Фоновые потоки, которые будят сопрограммы; Job::wait() дожидается их всех
mutex backgroundMutex;
vector<thread> backgroundThreads;

void startBackground(function<void()> work) {
    lock_guard<mutex> lock(backgroundMutex);
    backgroundThreads.emplace_back(std::move(work));
}

void joinBackgroundThreads() {
    vector<thread> threads;
    {
        lock_guard<mutex> lock(backgroundMutex);
        threads.swap(backgroundThreads);
    }
    for (thread& t : threads) {
        t.join();
    }
}

// Задача, которая стартует сразу; wait() ждёт её завершения.
// Нужна, когда сопрограмму возобновляют другие потоки.
class Job {
public:
    struct promise_type {
        // Флаг живёт отдельно от кадра: его можно проверять и после уничтожения кадра
        shared_ptr<atomic<bool>> finished = make_shared<atomic<bool>>(false);
        exception_ptr error;

        Job get_return_object() { return Job(Handle::from_promise(*this)); }
        suspend_never initial_suspend() noexcept { return {}; }

        struct FinalAwaiter {
            bool await_ready() noexcept { return false; }
            void await_suspend(coroutine_handle<promise_type> handle) noexcept {
                shared_ptr<atomic<bool>> flag = handle.promise().finished;
                flag->store(true);
                flag->notify_all();
            }
            void await_resume() noexcept {}
        };
        FinalAwaiter final_suspend() noexcept { return {}; }

        void return_void() {}
        void unhandled_exception() { error = current_exception(); }
    };
    using Handle = coroutine_handle<promise_type>;

    explicit Job(Handle handle) : handle_(handle), finished_(handle.promise().finished) {}
    Job(const Job&) = delete;
    Job& operator=(const Job&) = delete;
    ~Job() {
        wait();
        handle_.destroy();
    }

    void wait() {
        finished_->wait(false);
        joinBackgroundThreads();
        if (handle_.promise().error) {
            rethrow_exception(exchange(handle_.promise().error, nullptr));
        }
    }

private:
    Handle handle_;
    shared_ptr<atomic<bool>> finished_;
};

// co_await reader.readBlock(): блок читается в фоновом потоке,
// сопрограмма в это время приостановлена
class AsyncFileReader {
public:
    AsyncFileReader(const string& fileName, size_t blockSize)
        : file_(fileName, ios::binary), blockSize_(blockSize) {}

    bool isOpen() const { return file_.is_open(); }

    auto readBlock() {
        struct ReadAwaiter {
            AsyncFileReader& reader;
            string block;

            bool await_ready() const noexcept { return false; }
            void await_suspend(coroutine_handle<> handle) {
                startBackground([this, handle] {
                    block = reader.readSync();
                    handle.resume();
                });
            }
            string await_resume() { return std::move(block); }
        };
        return ReadAwaiter{*this, {}};
    }

private:
    // Читает blockSize байт и дочитывает хвост символа UTF-8, чтобы не разрезать букву
    string readSync() {
        string block(blockSize_, '\0');
        file_.read(block.data(), static_cast<streamsize>(blockSize_));
        block.resize(static_cast<size_t>(file_.gcount()));
        while (file_ && !block.empty()) {
            int next = file_.peek();
            if (next == EOF || (next & 0xC0) != 0x80) {
                break;
            }
            block += static_cast<char>(file_.get());
        }
        return block;
    }

    ifstream file_;
    size_t blockSize_;
};

// Переводы строк и табуляции показываем видимыми символами
string visible(const string& text) {
    string result;
    for (char ch : text) {
        if (ch == '\n') result += "\\n";
        else if (ch == '\r') result += "\\r";
        else if (ch == '\t') result += "\\t";
        else result += ch;
    }
    return result;
}

Job readFileByBlocks(string fileName, size_t blockSize) {
    AsyncFileReader reader(fileName, blockSize);
    if (!reader.isOpen()) {
        cout << "Не удалось открыть файл " << fileName << "\n";
        co_return;
    }
    int number = 0;
    size_t total = 0;
    while (true) {
        string block = co_await reader.readBlock();
        if (block.empty()) {
            break;
        }
        total += block.size();
        cout << "Блок " << ++number << " (" << block.size() << " байт): " << visible(block) << "\n";
    }
    cout << "Прочитано блоков: " << number << ", байт: " << total << "\n";
}

void task13() {
    string fileName;
    int blockSize;
    if (!readTextOr("Файл", "poem.txt", fileName) ||
        !readIntOr("Размер блока, байт", 64, 4, 4096, blockSize)) {
        return;
    }
    cout << "\n";
    Job job = readFileByBlocks(fileName, blockSize);
    job.wait();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task13();
    return 0;
}
