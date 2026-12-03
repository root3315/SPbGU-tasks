#include <atomic>
#include <coroutine>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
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

Lazy<string> makeGreeting(string name) {
    cout << "  [сопрограмма] начала работу\n";
    string text = "Привет, " + name + "!";
    cout << "  [сопрограмма] результат готов\n";
    co_return text;
}

Lazy<int> sumRange(int from, int to) {
    cout << "  [сопрограмма] считаю сумму\n";
    int sum = 0;
    for (int i = from; i <= to; ++i) {
        sum += i;
    }
    co_return sum;
}

void task06() {
    string name;
    if (!readTextOr("Имя", "Мир", name)) {
        return;
    }

    cout << "\n1. Вызов makeGreeting: сопрограмма создана, но не запущена\n";
    Lazy<string> greeting = makeGreeting(name);
    cout << "   started = " << boolalpha << greeting.started() << "\n";

    cout << "2. Первый get() запускает сопрограмму\n";
    const string& first = greeting.get();
    cout << "   результат: " << first << ", started = " << greeting.started() << "\n";

    cout << "3. Повторный get(): сопрограмма уже завершена, значение берётся из promise\n";
    const string& second = greeting.get();
    cout << "   результат: " << second << "\n";

    cout << "4. Задача, к которой не обратились, не выполняется вовсе\n";
    Lazy<int> unused = sumRange(1, 100);
    cout << "   started = " << unused.started() << noboolalpha << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task06();
    return 0;
}
