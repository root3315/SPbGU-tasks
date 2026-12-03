#include <atomic>
#include <chrono>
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

// Обёртка без результата: стартует сразу и сама уничтожает свой кадр в конце
struct Detached {
    struct promise_type {
        Detached get_return_object() { return {}; }
        suspend_never initial_suspend() noexcept { return {}; }
        suspend_never final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { terminate(); }
    };
};

struct WhenAllState {
    atomic<int> remaining{0};
    coroutine_handle<> parent;
};

// Ждёт одну задачу; последняя завершившаяся будит родительскую сопрограмму
Detached runAndCount(Lazy<int>& task, WhenAllState& state) {
    try {
        co_await task;
    } catch (...) {
        // исключение сохранено в задаче, WhenAll пробросит его через get()
    }
    if (--state.remaining == 0) {
        state.parent.resume();
    }
}

// co_await WhenAll{tasks}: сопрограмма спит, пока не завершатся все задачи группы
struct WhenAll {
    vector<Lazy<int>>& tasks;
    WhenAllState state;

    bool await_ready() const noexcept { return tasks.empty(); }
    void await_suspend(coroutine_handle<> parent) {
        state.remaining = static_cast<int>(tasks.size());
        state.parent = parent;
        for (Lazy<int>& task : tasks) {
            runAndCount(task, state);
        }
    }
    vector<int> await_resume() {
        vector<int> results;
        for (Lazy<int>& task : tasks) {
            results.push_back(task.get());
        }
        return results;
    }
};

Lazy<int> download(string name, int ms, int size) {
    cout << "  " << name << ": старт, займёт " << ms << " мс\n";
    co_await SleepFor{chrono::milliseconds(ms)};
    cout << "  " << name << ": готово\n";
    co_return size;
}

Job downloadAll() {
    auto start = chrono::steady_clock::now();
    vector<Lazy<int>> tasks;
    tasks.push_back(download("A", 300, 120));
    tasks.push_back(download("B", 100, 40));
    tasks.push_back(download("C", 200, 75));

    cout << "Запускаем три задачи и ждём все\n";
    vector<int> sizes = co_await WhenAll{tasks, {}};

    int total = 0;
    for (int size : sizes) {
        total += size;
    }
    cout << "Все задачи завершены за ≈ " << roundedElapsed(start) << " мс (по очереди было бы 600 мс)\n";
    cout << "Результаты: A = " << sizes[0] << ", B = " << sizes[1] << ", C = " << sizes[2]
         << ", сумма " << total << "\n";
}

void task14() {
    Job job = downloadAll();
    job.wait();
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task14();
    return 0;
}
