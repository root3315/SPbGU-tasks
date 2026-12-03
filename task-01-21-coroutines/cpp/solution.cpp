#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <coroutine>
#include <exception>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>
#include <stop_token>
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

// Шаблон: один и тот же генератор работает для int, double и других чисел
template <typename T>
Generator<T> progression(T start, T step, T limit) {
    // Шаг больше нуля — идём вверх до предела, меньше нуля — вниз
    for (T value = start; step > 0 ? value <= limit : value >= limit; value += step) {
        co_yield value;
    }
}

void task01() {
    int start, step, limit;
    if (!readIntOr("Начало", 1, -10000, 10000, start) ||
        !readIntOr("Шаг", 3, -10000, 10000, step) ||
        !readIntOr("Предел", 20, -10000, 10000, limit)) {
        return;
    }
    if (step == 0) {
        cout << "Шаг не может быть равен нулю\n";
        return;
    }

    cout << "\nПрогрессия (int):";
    int count = 0;
    for (int value : progression(start, step, limit)) {
        cout << " " << value;
        ++count;
    }
    cout << (count == 0 ? " пусто" : "") << "\nЭлементов: " << count << "\n";

    cout << "\nТот же шаблон для double (начало 0.5, шаг 0.25, предел 2):";
    for (double value : progression(0.5, 0.25, 2.0)) {
        cout << " " << value;
    }
    cout << "\n";
}

bool isPrime(int number) {
    if (number < 2) {
        return false;
    }
    for (int divisor = 2; divisor * divisor <= number; ++divisor) {
        if (number % divisor == 0) {
            return false;
        }
    }
    return true;
}

// Перебирает числа подряд, но наружу через co_yield отдаёт только простые
Generator<int> primesUpTo(int limit) {
    for (int number = 2; number <= limit; ++number) {
        if (isPrime(number)) {
            co_yield number;
        }
    }
}

void task02() {
    int limit;
    if (!readIntOr("Верхняя граница", 100, 2, 100000, limit)) {
        return;
    }
    cout << "\nПростые числа до " << limit << ":\n";
    int count = 0;
    for (int prime : primesUpTo(limit)) {
        cout << setw(7) << prime;
        if (++count % 10 == 0) {
            cout << "\n";
        }
    }
    if (count % 10 != 0) {
        cout << "\n";
    }
    cout << "Всего: " << count << "\n";
}

// Вектор передаётся по значению: сопрограмма хранит копию в своём кадре.
// Ссылка на чужой вектор могла бы стать недействительной между итерациями.
Generator<vector<int>> chunks(vector<int> data, size_t size) {
    for (size_t begin = 0; begin < data.size(); begin += size) {
        size_t end = min(begin + size, data.size());
        co_yield vector<int>(data.begin() + begin, data.begin() + end);
    }
}

bool readNumberList(vector<int>& numbers) {
    string line;
    while (readLine("Числа через пробел (Enter — от 1 до 10): ", line)) {
        numbers.clear();
        if (trim(line).empty()) {
            for (int i = 1; i <= 10; ++i) {
                numbers.push_back(i);
            }
            return true;
        }
        istringstream iss(line);
        string word;
        bool valid = true;
        while (valid && iss >> word) {
            int value = 0;
            valid = parseNumber(word, value);
            if (valid) {
                numbers.push_back(value);
            }
        }
        if (valid) {
            return true;
        }
        cout << "Ошибка: нужны целые числа через пробел\n";
    }
    return false;
}

void task03() {
    vector<int> numbers;
    int size;
    if (!readNumberList(numbers) || !readIntOr("Размер пакета", 3, 1, 1000, size)) {
        return;
    }
    cout << "\n";
    int number = 0;
    for (const vector<int>& chunk : chunks(numbers, size)) {
        cout << "Пакет " << ++number << ":";
        for (int value : chunk) {
            cout << " " << value;
        }
        cout << "\n";
    }
}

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

// n! = n * (n - 1)!: вложенная задача ждётся через co_await, результат — через co_return
Lazy<unsigned long long> factorial(int n) {
    if (n <= 1) {
        cout << "  " << n << "! = 1\n";
        co_return 1ULL;
    }
    unsigned long long previous = co_await factorial(n - 1);
    unsigned long long result = n * previous;
    cout << "  " << n << "! = " << result << "\n";
    co_return result;
}

void task07() {
    int n;
    if (!readIntOr("n (0–20)", 10, 0, 20, n)) {
        return;
    }
    Lazy<unsigned long long> task = factorial(n);
    cout << "\nЗадача создана, вычисление ещё не начато\n";
    cout << "Вызываем get():\n";
    unsigned long long result = task.get();
    cout << "Ответ: " << n << "! = " << result << "\n";
}

// Первая сопрограмма генерирует числа
Generator<int> numbersUpTo(int count) {
    for (int i = 1; i <= count; ++i) {
        cout << "  генератор: " << i << "\n";
        co_yield i;
    }
}

// Вторая принимает их итерацией, возводит в квадрат и возвращает сумму через co_return
Lazy<long long> sumOfSquares(Generator<int> numbers) {
    long long total = 0;
    for (int number : numbers) {
        long long square = 1LL * number * number;
        total += square;
        cout << "  квадрат: " << number << "^2 = " << square << ", сумма " << total << "\n";
    }
    co_return total;
}

void task08() {
    int count;
    if (!readIntOr("Сколько чисел", 5, 1, 1000, count)) {
        return;
    }
    Lazy<long long> chain = sumOfSquares(numbersUpTo(count));
    cout << "\nЦепочка собрана, пока ничего не выполнялось\n";
    long long total = chain.get();
    cout << "Итог: " << total << "\n";
}

Lazy<long long> slowSquareSum(int n, int& runs) {
    ++runs;
    cout << "    [сопрограмма] вычисление №" << runs << "\n";
    long long sum = 0;
    for (int i = 1; i <= n; ++i) {
        sum += 1LL * i * i;
    }
    co_return sum;
}

// Для сравнения: задача без кэша создаёт сопрограмму заново при каждом запросе
class Recomputing {
public:
    explicit Recomputing(function<Lazy<long long>()> factory) : factory_(std::move(factory)) {}
    long long get() { return factory_().get(); }

private:
    function<Lazy<long long>()> factory_;
};

void task09() {
    int n;
    if (!readIntOr("n для суммы квадратов 1..n", 1000, 1, 1000000, n)) {
        return;
    }

    // Lazy::get() запускает сопрограмму только при первом вызове,
    // дальше отдаёт значение, сохранённое в promise
    int cachedRuns = 0;
    Lazy<long long> cached = slowSquareSum(n, cachedRuns);
    cout << "\nС кэшем, три вызова get():\n";
    for (int call = 1; call <= 3; ++call) {
        long long value = cached.get();
        cout << "  get() №" << call << " = " << value << "\n";
    }

    int plainRuns = 0;
    Recomputing plain([n, &plainRuns] { return slowSquareSum(n, plainRuns); });
    cout << "\nБез кэша, три вызова get():\n";
    for (int call = 1; call <= 3; ++call) {
        long long value = plain.get();
        cout << "  get() №" << call << " = " << value << "\n";
    }

    cout << "\nВычислений с кэшем: " << cachedRuns << ", без кэша: " << plainRuns << "\n";
}

// Задача, которую после завершения можно перезапустить с новыми аргументами:
// старый кадр уничтожается, вместо него создаётся новая сопрограмма
template <typename T, typename Arg>
class RestartableTask {
public:
    using Factory = Lazy<T> (*)(Arg);

    RestartableTask(Factory factory, Arg arg) : factory_(factory), task_(factory(arg)) {}

    T& get() { return task_.get(); }
    bool finished() const { return task_.started() && task_.done(); }

    bool reset(Arg arg) {
        if (!finished()) {
            return false;  // сбрасывать можно только завершённую задачу
        }
        task_ = factory_(arg);
        return true;
    }

private:
    Factory factory_;
    Lazy<T> task_;
};

Lazy<long long> sumUpTo(int n) {
    cout << "  [сопрограмма] сумма от 1 до " << n << "\n";
    long long sum = 0;
    for (int i = 1; i <= n; ++i) {
        sum += i;
    }
    co_return sum;
}

void printReset(bool done) {
    cout << (done ? "выполнен" : "отклонён: задача ещё не завершена") << "\n";
}

void task10() {
    int first, second;
    if (!readIntOr("Первое n", 10, 1, 1000000, first) ||
        !readIntOr("Новое n", 100, 1, 1000000, second)) {
        return;
    }

    RestartableTask<long long, int> task(sumUpTo, first);
    cout << "\nreset до запуска: ";
    printReset(task.reset(second));

    long long result = task.get();
    cout << "Результат: " << result << "\n";

    cout << "reset(" << second << "): ";
    printReset(task.reset(second));
    result = task.get();
    cout << "Результат после сброса: " << result << "\n";
}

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

Job timerDemo(int delay, thread::id mainThread) {
    auto start = chrono::steady_clock::now();
    for (int ms : {delay, 2 * delay}) {
        co_await SleepFor{chrono::milliseconds(ms)};
        cout << "Проснулась после паузы " << ms << " мс, с начала прошло ≈ " << roundedElapsed(start)
             << " мс, поток: " << (this_thread::get_id() == mainThread ? "главный" : "фоновый") << "\n";
    }
}

void task12() {
    int delay;
    if (!readIntOr("Пауза, мс", 300, 100, 3000, delay)) {
        return;
    }
    cout << "\nСопрограмма запущена и сразу уснула\n";
    Job job = timerDemo(delay, this_thread::get_id());
    cout << "Главный поток не заблокирован: управление вернулось из сопрограммы\n";
    job.wait();
    cout << "Сопрограмма завершилась\n";
}

// co_await reader.readBlock(): блок читается в фоновом потоке,
// сопрограмма в это время приостановлена
class AsyncFileReader {
public:
    AsyncFileReader(const string& fileName, size_t blockSize)
        : file_(fileName, ios::binary), blockSize_(blockSize) {}

    bool isOpen() const { return file_.is_open(); }

    auto readBlock() {
        struct ReadAwaiter {
            AsyncFileReader& reader;
            string block;

            bool await_ready() const noexcept { return false; }
            void await_suspend(coroutine_handle<> handle) {
                startBackground([this, handle] {
                    block = reader.readSync();
                    handle.resume();
                });
            }
            string await_resume() { return std::move(block); }
        };
        return ReadAwaiter{*this, {}};
    }

private:
    // Читает blockSize байт и дочитывает хвост символа UTF-8, чтобы не разрезать букву
    string readSync() {
        string block(blockSize_, '\0');
        file_.read(block.data(), static_cast<streamsize>(blockSize_));
        block.resize(static_cast<size_t>(file_.gcount()));
        while (file_ && !block.empty()) {
            int next = file_.peek();
            if (next == EOF || (next & 0xC0) != 0x80) {
                break;
            }
            block += static_cast<char>(file_.get());
        }
        return block;
    }

    ifstream file_;
    size_t blockSize_;
};

// Переводы строк и табуляции показываем видимыми символами
string visible(const string& text) {
    string result;
    for (char ch : text) {
        if (ch == '\n') result += "\\n";
        else if (ch == '\r') result += "\\r";
        else if (ch == '\t') result += "\\t";
        else result += ch;
    }
    return result;
}

Job readFileByBlocks(string fileName, size_t blockSize) {
    AsyncFileReader reader(fileName, blockSize);
    if (!reader.isOpen()) {
        cout << "Не удалось открыть файл " << fileName << "\n";
        co_return;
    }
    int number = 0;
    size_t total = 0;
    while (true) {
        string block = co_await reader.readBlock();
        if (block.empty()) {
            break;
        }
        total += block.size();
        cout << "Блок " << ++number << " (" << block.size() << " байт): " << visible(block) << "\n";
    }
    cout << "Прочитано блоков: " << number << ", байт: " << total << "\n";
}

void task13() {
    string fileName;
    int blockSize;
    if (!readTextOr("Файл", "poem.txt", fileName) ||
        !readIntOr("Размер блока, байт", 64, 4, 4096, blockSize)) {
        return;
    }
    cout << "\n";
    Job job = readFileByBlocks(fileName, blockSize);
    job.wait();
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

// Генератор проверяет stop_token на каждой итерации и завершается,
// как только поступил запрос на отмену
Generator<int> countUntilStopped(stop_token token) {
    for (int i = 1;; ++i) {
        if (token.stop_requested()) {
            cout << "  генератор: отмена перед числом " << i << ", выхожу\n";
            co_return;
        }
        co_yield i;
    }
}

void task19() {
    int limit;
    if (!readIntOr("После какого числа отменить", 5, 1, 1000, limit)) {
        return;
    }
    cout << "\n";

    mutex m;
    condition_variable cv;
    bool reachedLimit = false;
    bool mayContinue = false;

    // jthread передаёт в функцию свой stop_token
    jthread worker([&](stop_token token) {
        for (int value : countUntilStopped(token)) {
            cout << "  поток: получено " << value << "\n";
            if (value == limit) {
                unique_lock<mutex> lock(m);
                reachedLimit = true;
                cv.notify_all();
                cv.wait(lock, [&] { return mayContinue; });  // ждём, пока главный поток отменит
            }
        }
        cout << "  поток: генератор завершился\n";
    });

    stop_callback onStop(worker.get_stop_token(), [] {
        cout << "  stop_callback: получен запрос на отмену\n";
    });

    {
        unique_lock<mutex> lock(m);
        cv.wait(lock, [&] { return reachedLimit; });
    }
    cout << "Главный поток: request_stop()\n";
    worker.request_stop();
    {
        lock_guard<mutex> lock(m);
        mayContinue = true;
    }
    cv.notify_all();
    worker.join();
}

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

    ios defaultFormat(nullptr);
    defaultFormat.copyfmt(cout);  // исходные настройки вывода

    while (true) {
        cout << "\n=============================================\n";
        cout << " 1. Генератор арифметической прогрессии\n";
        cout << " 2. Фильтрация простых чисел\n";
        cout << " 3. Пакетная обработка данных\n";
        cout << " 4. Генератор случайных чисел\n";
        cout << " 6. Простейший ленивый тип\n";
        cout << " 7. Отложенное вычисление факториала\n";
        cout << " 8. Цепочка вычислений\n";
        cout << " 9. Кэширование результатов\n";
        cout << "10. Сопрограмма сброса состояния\n";
        cout << "11. Ленивый поиск в текстовом потоке\n";
        cout << "12. Кастомный таймер\n";
        cout << "13. Асинхронное чтение файла по частям\n";
        cout << "14. Ожидание завершения группы задач\n";
        cout << "15. Ограничение частоты запросов\n";
        cout << "16. Простейший пул потоков для сопрограмм\n";
        cout << "17. Перехват и проброс исключений\n";
        cout << "18. Кастомный аллокатор памяти\n";
        cout << "19. Асинхронный генератор с поддержкой отмены\n";
        cout << "20. Конечный автомат на основе сопрограмм\n";
        cout << "21. Мини-фреймворк событийного цикла\n";
        cout << " 0. Выход\n";
        cout << "=============================================\n";

        string line;
        if (!readLine("Номер задачи -> ", line)) {
            break;  // ввод закрыт: просто завершаем программу
        }
        int choice = -1;
        if (!parseNumber(line, choice)) {
            choice = -1;
        }
        if (choice == 0) {
            break;
        }

        cout << "\n";
        switch (choice) {
            case 1: task01(); break;
            case 2: task02(); break;
            case 3: task03(); break;
            case 4: task04(); break;
            case 6: task06(); break;
            case 7: task07(); break;
            case 8: task08(); break;
            case 9: task09(); break;
            case 10: task10(); break;
            case 11: task11(); break;
            case 12: task12(); break;
            case 13: task13(); break;
            case 14: task14(); break;
            case 15: task15(); break;
            case 16: task16(); break;
            case 17: task17(); break;
            case 18: task18(); break;
            case 19: task19(); break;
            case 20: task20(); break;
            case 21: task21(); break;
            default: cout << "Нет такой задачи\n"; break;
        }
        cout.copyfmt(defaultFormat);  // задача могла включить boolalpha, setw и т.п.
    }
    return 0;
}
