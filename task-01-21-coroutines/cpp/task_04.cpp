#include <algorithm>
#include <atomic>
#include <coroutine>
#include <exception>
#include <functional>
#include <iomanip>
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

// Генератор minstd: формула задана явно, поэтому последовательность одинакова
// на любом компиляторе (std::uniform_int_distribution этого не гарантирует)
class MinStdRandom {
public:
    explicit MinStdRandom(unsigned seed) : state_(seed % MODULUS == 0 ? 1 : seed % MODULUS) {}

    int between(int low, int high) {
        state_ = static_cast<unsigned>(static_cast<unsigned long long>(state_) * 48271 % MODULUS);
        return low + static_cast<int>(state_ % static_cast<unsigned>(high - low + 1));
    }

private:
    static constexpr unsigned MODULUS = 2147483647;
    unsigned state_;
};

// Бесконечный поток: каждое число отличается от предыдущего на шаг вверх или вниз.
// Фиксированный шаг — всегда step, динамический — случайный от 1 до step.
Generator<int> randomWalk(int low, int high, int step, bool dynamicStep, unsigned seed) {
    MinStdRandom random(seed);
    int value = random.between(low, high);
    while (true) {
        co_yield value;
        int delta = dynamicStep ? random.between(1, step) : step;
        value += random.between(0, 1) == 0 ? -delta : delta;
        if (value > high) value = high - (value - high);  // отражаемся от границ
        if (value < low) value = low + (low - value);
        value = clamp(value, low, high);
    }
}

void task04() {
    int low, high, step, mode, count, seed;
    if (!readIntOr("Минимум", 0, -1000000, 1000000, low) ||
        !readIntOr("Максимум", 100, -1000000, 1000000, high)) {
        return;
    }
    if (high <= low) {
        cout << "Максимум должен быть больше минимума\n";
        return;
    }
    if (!readIntOr("Шаг", 5, 1, 1000000, step) ||
        !readIntOr("Шаг: 1 — фиксированный, 2 — динамический", 1, 1, 2, mode) ||
        !readIntOr("Сколько чисел взять", 15, 1, 1000, count) ||
        !readIntOr("Зерно генератора", 42, 1, 2147483646, seed)) {
        return;
    }

    cout << "\n";
    int taken = 0;
    for (int value : randomWalk(low, high, step, mode == 2, seed)) {
        cout << setw(8) << value;
        if (++taken % 10 == 0) {
            cout << "\n";
        }
        if (taken == count) {
            break;  // поток бесконечный: просто перестаём его возобновлять
        }
    }
    if (count % 10 != 0) {
        cout << "\n";
    }
    cout << "Взято чисел: " << count << ", генератор остановлен на co_yield и уничтожен\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task04();
    return 0;
}
