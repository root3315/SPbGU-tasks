#include <atomic>
#include <chrono>
#include <coroutine>
#include <exception>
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

// Объект ожидания: приостанавливает сопрограмму, фоновый поток будит её через duration
struct SleepFor {
    chrono::milliseconds duration;

    bool await_ready() const noexcept { return duration.count() <= 0; }
    void await_suspend(coroutine_handle<> handle) const {
        chrono::milliseconds delay = duration;
        startBackground([handle, delay] {
            this_thread::sleep_for(delay);
            handle.resume();
        });
    }
    void await_resume() const noexcept {}
};

// Миллисекунды с момента start, округлённые до 100: таймеры ОС неточны на несколько мс
long long roundedElapsed(chrono::steady_clock::time_point start) {
    long long ms = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - start).count();
    return (ms + 50) / 100 * 100;
}

// Пропускает запрос сразу, если с предыдущего прошло не меньше interval,
// иначе приостанавливает сопрограмму на оставшееся время
class RateLimiter {
public:
    explicit RateLimiter(chrono::milliseconds interval) : interval_(interval) {}

    SleepFor acquire() {
        auto now = chrono::steady_clock::now();
        chrono::milliseconds wait{0};
        if (hasPrevious_ && previous_ + interval_ > now) {
            wait = chrono::ceil<chrono::milliseconds>(previous_ + interval_ - now);
        }
        previous_ = now + wait;
        hasPrevious_ = true;
        return SleepFor{wait};
    }

private:
    chrono::milliseconds interval_;
    chrono::steady_clock::time_point previous_;
    bool hasPrevious_ = false;
};

Job sendRequests(int count) {
    RateLimiter limiter(chrono::milliseconds(1000));
    auto start = chrono::steady_clock::now();
    for (int i = 1; i <= count; ++i) {
        co_await limiter.acquire();
        long long tenths = roundedElapsed(start) / 100;
        cout << "Запрос " << i << " отправлен, t ≈ " << tenths / 10 << "." << tenths % 10 << " с\n";
    }
}

void task15() {
    int count;
    if (!readIntOr("Сколько запросов", 4, 1, 10, count)) {
        return;
    }
    cout << "\n";
    Job job = sendRequests(count);
    job.wait();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task15();
    return 0;
}
