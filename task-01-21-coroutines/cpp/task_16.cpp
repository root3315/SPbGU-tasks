#include <atomic>
#include <chrono>
#include <condition_variable>
#include <coroutine>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <queue>
#include <set>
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

class ThreadPool {
public:
    explicit ThreadPool(int size) {
        for (int i = 1; i <= size; ++i) {
            workers_.emplace_back([this, i] { work(i); });
        }
    }

    ~ThreadPool() {
        {
            lock_guard<mutex> lock(mutex_);
            stopping_ = true;
        }
        ready_.notify_all();
        for (thread& worker : workers_) {
            worker.join();
        }
    }

    // co_await pool.schedule(): сопрограмма встаёт в очередь
    // и продолжится в том потоке пула, который первым освободится
    auto schedule() {
        struct ScheduleAwaiter {
            ThreadPool& pool;
            bool await_ready() const noexcept { return false; }
            void await_suspend(coroutine_handle<> handle) const { pool.enqueue(handle); }
            void await_resume() const noexcept {}
        };
        return ScheduleAwaiter{*this};
    }

    static int currentWorker() { return workerNumber; }

private:
    void enqueue(coroutine_handle<> handle) {
        {
            lock_guard<mutex> lock(mutex_);
            queue_.push(handle);
        }
        ready_.notify_one();
    }

    void work(int number) {
        workerNumber = number;
        while (true) {
            coroutine_handle<> handle;
            {
                unique_lock<mutex> lock(mutex_);
                ready_.wait(lock, [this] { return stopping_ || !queue_.empty(); });
                if (queue_.empty()) {
                    return;
                }
                handle = queue_.front();
                queue_.pop();
            }
            handle.resume();
        }
    }

    static inline thread_local int workerNumber = 0;  // 0 — поток не из пула
    vector<thread> workers_;
    queue<coroutine_handle<>> queue_;
    mutex mutex_;
    condition_variable ready_;
    bool stopping_ = false;
};

Job stepsInPool(ThreadPool& pool, int steps) {
    long long sum = 0;
    set<int> usedWorkers;
    for (int step = 1; step <= steps; ++step) {
        co_await pool.schedule();
        sum += 1LL * step * step;
        usedWorkers.insert(ThreadPool::currentWorker());
        cout << "Шаг " << step << ": поток пула #" << ThreadPool::currentWorker() << "\n";
        this_thread::sleep_for(chrono::milliseconds(20));  // имитация работы
    }
    cout << "Сумма квадратов: " << sum << ", задействовано потоков пула: " << usedWorkers.size() << "\n";
}

void task16() {
    int size, steps;
    if (!readIntOr("Потоков в пуле", 4, 1, 16, size) || !readIntOr("Шагов", 6, 1, 50, steps)) {
        return;
    }
    cout << "\n";
    ThreadPool pool(size);
    Job job = stepsInPool(pool, steps);
    job.wait();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task16();
    return 0;
}
