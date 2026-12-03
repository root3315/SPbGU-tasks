#include <atomic>
#include <coroutine>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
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

enum class CharacterState { Idle, Run, Attack };
enum class Command { Run, Attack, Stop, Exit, Unknown };

string stateName(CharacterState state) {
    switch (state) {
        case CharacterState::Idle: return "Ожидание";
        case CharacterState::Run: return "Бег";
        case CharacterState::Attack: return "Атака";
    }
    return "";
}

// Персонаж — сопрограмма: между командами она приостановлена на co_await,
// а send() кладёт команду в promise и возобновляет её
class Character {
public:
    struct promise_type {
        Command command = Command::Unknown;
        CharacterState state = CharacterState::Idle;

        Character get_return_object() { return Character(Handle::from_promise(*this)); }
        suspend_never initial_suspend() noexcept { return {}; }
        suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { terminate(); }
    };
    using Handle = coroutine_handle<promise_type>;

    // co_await NextCommand{state}: публикуем текущее состояние и ждём команду
    struct NextCommand {
        CharacterState state;
        promise_type* promise = nullptr;

        bool await_ready() const noexcept { return false; }
        void await_suspend(Handle handle) noexcept {
            promise = &handle.promise();
            promise->state = state;
        }
        Command await_resume() const noexcept { return promise->command; }
    };

    explicit Character(Handle handle) : handle_(handle) {}
    Character(const Character&) = delete;
    Character& operator=(const Character&) = delete;
    ~Character() { handle_.destroy(); }

    void send(Command command) {
        handle_.promise().command = command;
        handle_.resume();
    }
    bool finished() const { return handle_.done(); }
    CharacterState state() const { return handle_.promise().state; }

private:
    Handle handle_;
};

Character characterLogic() {
    CharacterState state = CharacterState::Idle;
    int combo = 0;
    while (true) {
        Command command = co_await Character::NextCommand{state};
        if (command == Command::Exit) {
            cout << "  персонаж уходит из игры\n";
            co_return;
        }
        CharacterState next = state;
        switch (command) {
            case Command::Run: next = CharacterState::Run; break;
            case Command::Stop: next = CharacterState::Idle; break;
            case Command::Attack:
                if (state == CharacterState::Idle) {
                    cout << "  нельзя атаковать с места: сначала бег\n";
                    continue;
                }
                next = CharacterState::Attack;
                break;
            default:
                cout << "  неизвестная команда\n";
                continue;
        }
        combo = next == CharacterState::Attack ? combo + 1 : 0;
        if (next == state && next != CharacterState::Attack) {
            cout << "  уже в состоянии «" << stateName(state) << "»\n";
        } else if (next == state) {
            cout << "  серия атак: " << combo << "\n";
        } else {
            cout << "  " << stateName(state) << " -> " << stateName(next) << "\n";
        }
        state = next;
    }
}

Command parseCommand(const string& text) {
    if (text == "бег") return Command::Run;
    if (text == "атака") return Command::Attack;
    if (text == "стоп") return Command::Stop;
    if (text == "выход") return Command::Exit;
    return Command::Unknown;
}

void task20() {
    cout << "Команды: бег, атака, стоп, выход\n";
    Character hero = characterLogic();  // дошла до первого co_await и ждёт команду
    while (!hero.finished()) {
        string line;
        Command command = Command::Exit;
        if (readLine("[" + stateName(hero.state()) + "] команда: ", line)) {
            command = parseCommand(trim(line));
        }
        hero.send(command);
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);        // ввод кириллицы в консоли Windows
    SetConsoleOutputCP(CP_UTF8);  // вывод кириллицы
#endif

    task20();
    return 0;
}
