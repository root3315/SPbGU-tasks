#include <atomic>
#include <coroutine>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <sstream>
#include <stdexcept>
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

// Ленивая задача: вызов сопрограммы только создаёт её, а выполнение начинается
// при первом get() или при co_await из другой сопрограммы.
// Результат и исключение хранятся в promise_type.
template <typename T>
class Lazy {
public:
    struct promise_type {
        optional<T> result;
        exception_ptr error;
        coroutine_handle<> continuation;  // сопрограмма, которая ждёт эту задачу

        Lazy get_return_object() { return Lazy(Handle::from_promise(*this)); }
        suspend_always initial_suspend() noexcept { return {}; }  // не стартуем сразу

        // По завершении управление сразу переходит к ожидающей сопрограмме
        struct FinalAwaiter {
            bool await_ready() noexcept { return false; }
            coroutine_handle<> await_suspend(coroutine_handle<promise_type> handle) noexcept {
                coroutine_handle<> next = handle.promise().continuation;
                return next ? next : noop_coroutine();
            }
            void await_resume() noexcept {}
        };
        FinalAwaiter final_suspend() noexcept { return {}; }

        void return_value(T value) { result = std::move(value); }
        void unhandled_exception() { error = current_exception(); }
    };
    using Handle = coroutine_handle<promise_type>;

    explicit Lazy(Handle handle) : handle_(handle) {}
    Lazy(Lazy&& other) noexcept
        : handle_(exchange(other.handle_, {})), started_(exchange(other.started_, false)) {}
    Lazy& operator=(Lazy&& other) noexcept {
        if (this != &other) {
            if (handle_) {
                handle_.destroy();
            }
            handle_ = exchange(other.handle_, {});
            started_ = exchange(other.started_, false);
        }
        return *this;
    }
    Lazy(const Lazy&) = delete;
    Lazy& operator=(const Lazy&) = delete;
    ~Lazy() {
        if (handle_) {
            handle_.destroy();
        }
    }

    bool started() const { return started_; }
    bool done() const { return handle_.done(); }

    // Получить результат; при первом вызове сопрограмма запускается
    T& get() {
        if (!started_) {
            started_ = true;
            handle_.resume();
        }
        if (!handle_.done()) {
            throw logic_error("задача ещё выполняется");
        }
        return result();
    }

    // co_await задачи из другой сопрограммы
    auto operator co_await() noexcept {
        struct Awaiter {
            Lazy& task;
            bool await_ready() noexcept { return task.started_ && task.handle_.done(); }
            coroutine_handle<> await_suspend(coroutine_handle<> awaiting) noexcept {
                task.started_ = true;
                task.handle_.promise().continuation = awaiting;
                return task.handle_;  // сразу переходим к выполнению задачи
            }
            T& await_resume() { return task.result(); }
        };
        return Awaiter{*this};
    }

private:
    T& result() {
        if (handle_.promise().error) {
            rethrow_exception(handle_.promise().error);
        }
        return *handle_.promise().result;
    }

    Handle handle_;
    bool started_ = false;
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

// unhandled_exception() в Lazy сохраняет исключение, а get() бросает его снова
Lazy<double> divide(double a, double b) {
    if (b == 0) {
        throw runtime_error("деление на ноль");
    }
    co_return a / b;
}

Lazy<int> parsePositive(string text) {
    int value;
    if (!parseNumber(text, value)) {
        throw invalid_argument("\"" + text + "\" — не целое число");
    }
    if (value <= 0) {
        throw out_of_range(text + " — не положительное число");
    }
    co_return value;
}

// Исключение из вложенной задачи проходит через co_await во внешнюю
Lazy<int> sumPositives(vector<string> texts) {
    int sum = 0;
    for (const string& text : texts) {
        sum += co_await parsePositive(text);
    }
    co_return sum;
}

void showDivision(double a, double b) {
    Lazy<double> task = divide(a, b);
    cout << a << " / " << b << " = ";
    try {
        double result = task.get();
        cout << result << "\n";
    } catch (const exception& error) {
        cout << "исключение: " << error.what() << "\n";
    }
}

void showSum(const vector<string>& texts) {
    Lazy<int> task = sumPositives(texts);
    cout << "Сумма [";
    for (size_t i = 0; i < texts.size(); ++i) {
        cout << (i ? ", " : "") << texts[i];
    }
    cout << "]: ";
    try {
        int result = task.get();
        cout << result << "\n";
    } catch (const invalid_argument& error) {
        cout << "неверный аргумент: " << error.what() << "\n";
    } catch (const out_of_range& error) {
        cout << "вне диапазона: " << error.what() << "\n";
    }
}

void task17() {
    int a, b;
    if (!readIntOr("Делимое", 10, -1000000, 1000000, a) ||
        !readIntOr("Делитель", 0, -1000000, 1000000, b)) {
        return;
    }
    cout << "\n";
    showDivision(a, b);
    showDivision(7, 2);
    showSum({"1", "2", "3"});
    showSum({"4", "abc", "5"});
    showSum({"8", "-2"});
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task17();
    return 0;
}
