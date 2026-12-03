#include <atomic>
#include <coroutine>
#include <exception>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <new>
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

// Пул блоков: освобождённый кадр не возвращается системе,
// а отдаётся следующей сопрограмме с кадром того же размера
class FramePool {
public:
    ~FramePool() {
        for (auto& entry : free_) {
            for (void* block : entry.second) {
                ::operator delete(block);
            }
        }
    }

    void* allocate(size_t size) {
        ++allocations;
        vector<void*>& blocks = free_[size];
        if (!blocks.empty()) {
            void* block = blocks.back();
            blocks.pop_back();
            ++reused;
            cout << "    [new] кадр " << size << " байт: блок из пула\n";
            return block;
        }
        cout << "    [new] кадр " << size << " байт: новый блок\n";
        return ::operator new(size);
    }

    void release(void* block, size_t size) {
        ++releases;
        free_[size].push_back(block);
        cout << "    [delete] кадр " << size << " байт: блок вернулся в пул\n";
    }

    int allocations = 0, releases = 0, reused = 0;

private:
    map<size_t, vector<void*>> free_;
};

FramePool framePool;

// Сопрограмма с собственными operator new / operator delete в promise_type:
// компилятор выделяет кадр через них, а не через глобальный new
class PooledTask {
public:
    struct promise_type {
        long long value = 0;

        static void* operator new(size_t size) { return framePool.allocate(size); }
        static void operator delete(void* block, size_t size) { framePool.release(block, size); }

        PooledTask get_return_object() { return PooledTask(Handle::from_promise(*this)); }
        suspend_always initial_suspend() noexcept { return {}; }
        suspend_always final_suspend() noexcept { return {}; }
        void return_value(long long result) { value = result; }
        void unhandled_exception() { terminate(); }
    };
    using Handle = coroutine_handle<promise_type>;

    explicit PooledTask(Handle handle) : handle_(handle) {}
    PooledTask(const PooledTask&) = delete;
    PooledTask& operator=(const PooledTask&) = delete;
    ~PooledTask() { handle_.destroy(); }

    long long get() {
        if (!handle_.done()) {
            handle_.resume();
        }
        return handle_.promise().value;
    }

private:
    Handle handle_;
};

PooledTask cube(int n) {
    co_return 1LL * n * n * n;
}

void task18() {
    int count;
    if (!readIntOr("Сколько сопрограмм создать по очереди", 3, 1, 20, count)) {
        return;
    }
    cout << "\n";
    for (int n = 1; n <= count; ++n) {
        cout << "  сопрограмма cube(" << n << ")\n";
        PooledTask task = cube(n);
        long long result = task.get();
        cout << "    результат: " << result << "\n";
    }
    cout << "\nВыделений кадров: " << framePool.allocations << ", из них из пула: " << framePool.reused
         << ", освобождений: " << framePool.releases << "\n";
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task18();
    return 0;
}
