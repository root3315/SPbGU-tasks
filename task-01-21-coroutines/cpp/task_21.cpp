#include <algorithm>
#include <atomic>
#include <chrono>
#include <coroutine>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace std;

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

// Миллисекунды с момента start, округлённые до 100: таймеры ОС неточны на несколько мс
long long roundedElapsed(chrono::steady_clock::time_point start) {
    long long ms = chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now() - start).count();
    return (ms + 50) / 100 * 100;
}

// Событийный цикл: очередь готовых сопрограмм, таймеры и неблокирующий ввод-вывод
class EventLoop {
public:
    using Clock = chrono::steady_clock;

    void schedule(coroutine_handle<> handle) {
        if (handle && !handle.done()) {
            readyQueue_.push(handle);
        }
    }

    void scheduleAfter(chrono::milliseconds delay, coroutine_handle<> handle) {
        timers_.push(Timer{Clock::now() + delay, nextTimerId_++, handle});
    }

    // isReady опрашивается на каждом обороте цикла, без блокировки потока
    void watchIo(function<bool()> isReady, coroutine_handle<> handle) {
        ioWatchers_.push_back(IoWatcher{std::move(isReady), handle});
    }

    void run() {
        while (!readyQueue_.empty() || !timers_.empty() || !ioWatchers_.empty()) {
            runReady();
            wakeTimers();
            pollIo();
            idleIfNothingReady();
        }
    }

private:
    struct Timer {
        Clock::time_point wakeTime;
        long long id;  // при равном времени — в порядке постановки
        coroutine_handle<> handle;
        bool operator>(const Timer& other) const {
            return wakeTime != other.wakeTime ? wakeTime > other.wakeTime : id > other.id;
        }
    };

    struct IoWatcher {
        function<bool()> isReady;
        coroutine_handle<> handle;
    };

    // 1. Выполняем сопрограммы, готовые в этом обороте
    void runReady() {
        size_t count = readyQueue_.size();
        for (size_t i = 0; i < count; ++i) {
            coroutine_handle<> handle = readyQueue_.front();
            readyQueue_.pop();
            if (!handle.done()) {
                handle.resume();
            }
        }
    }

    // 2. Сработавшие таймеры переводим в очередь готовых
    void wakeTimers() {
        auto now = Clock::now();
        while (!timers_.empty() && timers_.top().wakeTime <= now) {
            schedule(timers_.top().handle);
            timers_.pop();
        }
    }

    // 3. Опрашиваем источники ввода-вывода
    void pollIo() {
        for (auto it = ioWatchers_.begin(); it != ioWatchers_.end();) {
            if (it->isReady()) {
                schedule(it->handle);
                it = ioWatchers_.erase(it);
            } else {
                ++it;
            }
        }
    }

    // 4. Если делать нечего, спим до ближайшего таймера, но не дольше 5 мс
    void idleIfNothingReady() {
        if (!readyQueue_.empty()) {
            return;
        }
        auto pause = chrono::milliseconds(5);
        if (!timers_.empty()) {
            auto untilTimer = chrono::duration_cast<chrono::milliseconds>(timers_.top().wakeTime - Clock::now());
            pause = clamp(untilTimer, chrono::milliseconds(0), pause);
        }
        if (pause.count() > 0) {
            this_thread::sleep_for(pause);
        }
    }

    queue<coroutine_handle<>> readyQueue_;
    priority_queue<Timer, vector<Timer>, greater<Timer>> timers_;
    vector<IoWatcher> ioWatchers_;
    long long nextTimerId_ = 0;
};

EventLoop* currentLoop = nullptr;

// Результат задачи: значение или ничего (для LoopTask<void>)
template <typename T>
struct LoopResult {
    optional<T> value;
    void return_value(T result) { value = std::move(result); }
    T take() { return std::move(*value); }
};

template <>
struct LoopResult<void> {
    void return_void() {}
    void take() {}
};

// Задача событийного цикла: стартует, когда её поставили в цикл (spawn) или ждут через co_await
template <typename T = void>
class LoopTask {
public:
    struct promise_type : LoopResult<T> {
        exception_ptr error;
        coroutine_handle<> continuation;

        LoopTask get_return_object() { return LoopTask(Handle::from_promise(*this)); }
        suspend_always initial_suspend() noexcept { return {}; }

        // Завершилась — сразу передаём управление ожидающей сопрограмме
        struct FinalAwaiter {
            bool await_ready() noexcept { return false; }
            coroutine_handle<> await_suspend(coroutine_handle<promise_type> handle) noexcept {
                coroutine_handle<> next = handle.promise().continuation;
                return next ? next : noop_coroutine();
            }
            void await_resume() noexcept {}
        };
        FinalAwaiter final_suspend() noexcept { return {}; }
        void unhandled_exception() { error = current_exception(); }
    };
    using Handle = coroutine_handle<promise_type>;

    explicit LoopTask(Handle handle) : handle_(handle) {}
    LoopTask(LoopTask&& other) noexcept : handle_(exchange(other.handle_, {})) {}
    LoopTask(const LoopTask&) = delete;
    LoopTask& operator=(const LoopTask&) = delete;
    ~LoopTask() {
        if (handle_) {
            handle_.destroy();
        }
    }

    void spawn(EventLoop& loop) { loop.schedule(handle_); }

    auto operator co_await() noexcept {
        struct Awaiter {
            Handle task;
            bool await_ready() noexcept { return task.done(); }
            coroutine_handle<> await_suspend(coroutine_handle<> awaiting) noexcept {
                task.promise().continuation = awaiting;
                return task;
            }
            T await_resume() {
                if (task.promise().error) {
                    rethrow_exception(task.promise().error);
                }
                return task.promise().take();
            }
        };
        return Awaiter{handle_};
    }

private:
    Handle handle_;
};

// Асинхронная пауза: сопрограмма регистрируется в таймерах цикла, поток не блокируется
struct AsyncSleep {
    chrono::milliseconds duration;
    bool await_ready() const noexcept { return duration.count() <= 0; }
    void await_suspend(coroutine_handle<> handle) const { currentLoop->scheduleAfter(duration, handle); }
    void await_resume() const noexcept {}
};

// Уступить очередь другим готовым задачам
struct YieldNow {
    bool await_ready() const noexcept { return false; }
    void await_suspend(coroutine_handle<> handle) const { currentLoop->schedule(handle); }
    void await_resume() const noexcept {}
};

// Имитация неблокирующего сокета: данные «приходят» из фонового потока
class MockSocket {
public:
    ~MockSocket() {
        if (sender_.joinable()) {
            sender_.join();
        }
    }

    void receiveLater(string data, chrono::milliseconds delay) {
        sender_ = thread([this, data = std::move(data), delay] {
            this_thread::sleep_for(delay);
            buffer_ = data;
            ready_.store(true);  // atomic: буфер записан до того, как флаг стал виден
        });
    }

    auto asyncRead() {
        struct ReadAwaiter {
            MockSocket& socket;
            bool await_ready() const noexcept { return socket.ready_.load(); }
            void await_suspend(coroutine_handle<> handle) const {
                MockSocket* source = &socket;
                currentLoop->watchIo([source] { return source->ready_.load(); }, handle);
            }
            string await_resume() const {
                socket.ready_.store(false);
                return socket.buffer_;
            }
        };
        return ReadAwaiter{*this};
    }

private:
    thread sender_;
    string buffer_;
    atomic<bool> ready_{false};
};

LoopTask<int> computeHeavyStep(int id) {
    cout << "[Worker " << id << "] начало вычислений\n";
    co_await AsyncSleep{chrono::milliseconds(300)};
    cout << "[Worker " << id << "] промежуточный шаг завершён\n";
    co_await YieldNow{};
    co_await AsyncSleep{chrono::milliseconds(200)};
    co_return id * 100;
}

LoopTask<> networkClient(MockSocket& socket) {
    cout << "[NetClient] жду ответ сервера (без блокировки)\n";
    string response = co_await socket.asyncRead();
    cout << "[NetClient] получены данные: \"" << response << "\"\n";
}

LoopTask<> orchestrator() {
    cout << "[Orchestrator] запуск дочерней задачи\n";
    int result = co_await computeHeavyStep(42);
    cout << "[Orchestrator] результат дочерней задачи: " << result << "\n";
}

LoopTask<> heartbeat() {
    for (int i = 1; i <= 3; ++i) {
        cout << "[Heartbeat] тик " << i << "\n";
        co_await AsyncSleep{chrono::milliseconds(200)};
    }
}

void task21() {
    EventLoop loop;
    currentLoop = &loop;

    MockSocket socket;
    socket.receiveLater("HTTP/1.1 200 OK {status: 'ready'}", chrono::milliseconds(450));

    // Три независимые задачи в одном потоке
    LoopTask<> first = orchestrator();
    LoopTask<> second = networkClient(socket);
    LoopTask<> third = heartbeat();
    first.spawn(loop);
    second.spawn(loop);
    third.spawn(loop);

    cout << "=== Запуск событийного цикла ===\n";
    auto start = chrono::steady_clock::now();
    loop.run();
    cout << "=== Все задачи завершены за ≈ " << roundedElapsed(start)
         << " мс (последовательно было бы ≈ 1550 мс) ===\n";
    currentLoop = nullptr;
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task21();
    return 0;
}
