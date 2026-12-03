#include <atomic>
#include <coroutine>
#include <exception>
#include <functional>
#include <iostream>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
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

// Генератор на сопрограмме: co_yield отдаёт значение и приостанавливает её,
// следующее значение вычисляется только когда цикл попросит его
template <typename T>
class Generator {
public:
    struct promise_type {
        optional<T> current;
        exception_ptr error;

        Generator get_return_object() { return Generator(Handle::from_promise(*this)); }
        suspend_always initial_suspend() noexcept { return {}; }
        suspend_always final_suspend() noexcept { return {}; }
        suspend_always yield_value(T value) {
            current = std::move(value);
            return {};
        }
        void return_void() {}
        void unhandled_exception() { error = current_exception(); }
    };
    using Handle = coroutine_handle<promise_type>;

    class Iterator {
    public:
        explicit Iterator(Handle handle) : handle_(handle) {}
        const T& operator*() const { return *handle_.promise().current; }
        Iterator& operator++() {
            advance(handle_);
            return *this;
        }
        bool operator==(default_sentinel_t) const { return handle_.done(); }

    private:
        Handle handle_;
    };

    explicit Generator(Handle handle) : handle_(handle) {}
    Generator(Generator&& other) noexcept : handle_(exchange(other.handle_, {})) {}
    Generator(const Generator&) = delete;
    Generator& operator=(const Generator&) = delete;
    ~Generator() {
        if (handle_) {
            handle_.destroy();
        }
    }

    Iterator begin() {
        advance(handle_);
        return Iterator(handle_);
    }
    default_sentinel_t end() { return {}; }

private:
    // Возобновить до следующего co_yield; исключение из сопрограммы пробрасывается сюда
    static void advance(Handle handle) {
        handle.resume();
        if (handle.promise().error) {
            rethrow_exception(handle.promise().error);
        }
    }

    Handle handle_;
};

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

const int VIRTUAL_LINES = 1000000;

// Виртуальный буфер на миллион строк: строка создаётся, только когда её запросили
Generator<string> virtualBuffer(int lineCount, int& produced) {
    const vector<string> words{"данные", "ошибка", "запрос", "ответ", "кэш", "таймер", "поток"};
    for (int i = 1; i <= lineCount; ++i) {
        ++produced;
        co_yield "строка " + to_string(i) + ": " + words[i % 7] + " " + words[(3 * i + 1) % 7];
    }
}

// Фильтр поверх другого генератора: пропускает только строки с подстрокой
Generator<string> grepLines(Generator<string> lines, string needle) {
    for (const string& line : lines) {
        if (line.find(needle) != string::npos) {
            co_yield line;
        }
    }
}

void task11() {
    string needle;
    int limit;
    if (!readTextOr("Подстрока", "ошибка", needle) ||
        !readIntOr("Сколько совпадений нужно", 3, 1, 100, limit)) {
        return;
    }

    cout << "\n";
    int produced = 0, found = 0;
    for (const string& line : grepLines(virtualBuffer(VIRTUAL_LINES, produced), needle)) {
        cout << "  " << line << "\n";
        if (++found == limit) {
            break;
        }
    }
    cout << "Найдено: " << found << ", прочитано строк: " << produced << " из " << VIRTUAL_LINES << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task11();
    return 0;
}
