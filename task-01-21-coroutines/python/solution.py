import heapq
import queue
import re
import sys
import threading
import time
from collections import deque


def read_line(prompt):
    """Читает строку целиком; None, если ввод закрыт."""
    try:
        line = input(prompt)
    except EOFError:
        print()
        return None
    if line.endswith("\r"):
        line = line[:-1]
    return line


def trim(text):
    return text.strip(" \t")


INT_PATTERN = re.compile(r"[+-]?[0-9]+")
INT_MIN, INT_MAX = -2**31, 2**31 - 1


def parse_int(text):
    """Целое число, как его читает поток >> int: строка целиком, диапазон int."""
    text = text.strip(" \t\n\v\f\r")
    if not INT_PATTERN.fullmatch(text):
        return None
    value = int(text)
    return value if INT_MIN <= value <= INT_MAX else None


def read_int_or(prompt, default, min_value, max_value):
    """Целое число из диапазона; пустой ввод — значение по умолчанию; None — ввод закрыт."""
    while True:
        line = read_line(f"{prompt} (Enter — {default}): ")
        if line is None:
            return None
        if not trim(line):
            return default
        value = parse_int(line)
        if value is not None and min_value <= value <= max_value:
            return value
        print(f"Ошибка: нужно целое число от {min_value} до {max_value}")


def read_text_or(prompt, default):
    """Строка; пустой ввод — текст по умолчанию; None — ввод закрыт."""
    text = read_line(f"{prompt} (Enter — {default}): ")
    if text is None:
        return None
    return trim(text) or default


def fmt_g(value):
    """Вывод числа так же, как cout << double без настроек."""
    return f"{value:g}"


class Lazy:
    """Ленивая задача: сопрограмма async def не выполняется, пока не вызван get()
    или пока её не ждут через await. Результат и исключение сохраняются."""

    def __init__(self, coroutine):
        self.coroutine = coroutine
        self.started = False
        self.done = False
        self.result = None
        self.error = None

    def get(self):
        if not self.started:
            self.started = True
            try:
                self.coroutine.send(None)
            except StopIteration as stop:
                self.result = stop.value
            except Exception as error:
                self.error = error
            else:
                raise RuntimeError("задача ещё выполняется")
            self.done = True
        return self._value()

    def __await__(self):
        if not self.started:
            self.started = True
            try:
                self.result = yield from self.coroutine.__await__()
            except Exception as error:
                self.error = error
            self.done = True
        return self._value()

    def _value(self):
        if self.error is not None:
            raise self.error
        return self.result

    def __del__(self):
        self.coroutine.close()  # незапущенная сопрограмма закрывается без предупреждения


background_lock = threading.Lock()
background_threads = []


def start_background(work):
    """Фоновый поток, который разбудит сопрограмму; Job.wait() дождётся всех."""
    thread = threading.Thread(target=work)
    with background_lock:
        background_threads.append(thread)
    thread.start()


def join_background_threads():
    with background_lock:
        threads = background_threads[:]
        background_threads.clear()
    for thread in threads:
        thread.join()


class Job:
    """Сопрограмма, которая стартует сразу. Объект ожидания получает job
    через suspend(job) и сам решает, когда вызвать job.resume()."""

    def __init__(self, coroutine, on_done=None):
        self.coroutine = coroutine
        self.on_done = on_done
        self.finished = threading.Event()
        self.result = None
        self.error = None
        self.resume()

    def resume(self, value=None):
        try:
            awaitable = self.coroutine.send(value)
        except StopIteration as stop:
            self.result = stop.value
            self._finish()
        except Exception as error:
            self.error = error
            self._finish()
        else:
            awaitable.suspend(self)

    def _finish(self):
        self.finished.set()
        if self.on_done:
            self.on_done(self)

    def wait(self):
        self.finished.wait()
        join_background_threads()
        if self.error is not None:
            raise self.error
        return self.result


class SleepFor:
    """Объект ожидания: фоновый поток будит сопрограмму через ms миллисекунд."""

    def __init__(self, ms):
        self.ms = ms

    def __await__(self):
        if self.ms > 0:
            yield self

    def suspend(self, job):
        def wake():
            time.sleep(self.ms / 1000)
            job.resume()
        start_background(wake)


def rounded_elapsed(start):
    """Миллисекунды с момента start, округлённые до 100: таймеры ОС неточны на несколько мс."""
    ms = int((time.monotonic() - start) * 1000)
    return (ms + 50) // 100 * 100


def progression(start, step, limit):
    """Генератор работает для любых чисел: int, float."""
    value = start
    while (value <= limit) if step > 0 else (value >= limit):
        yield value
        value += step


def task_01():
    start = read_int_or("Начало", 1, -10000, 10000)
    if start is None:
        return
    step = read_int_or("Шаг", 3, -10000, 10000)
    if step is None:
        return
    limit = read_int_or("Предел", 20, -10000, 10000)
    if limit is None:
        return
    if step == 0:
        print("Шаг не может быть равен нулю")
        return

    values = list(progression(start, step, limit))
    print()
    print("Прогрессия (int):" + ("".join(f" {v}" for v in values) if values else " пусто"))
    print(f"Элементов: {len(values)}")
    print()
    print("Тот же генератор для float (начало 0.5, шаг 0.25, предел 2):"
          + "".join(f" {fmt_g(v)}" for v in progression(0.5, 0.25, 2.0)))


def is_prime(number):
    if number < 2:
        return False
    divisor = 2
    while divisor * divisor <= number:
        if number % divisor == 0:
            return False
        divisor += 1
    return True


def primes_up_to(limit):
    """Перебирает числа подряд, но через yield отдаёт только простые."""
    for number in range(2, limit + 1):
        if is_prime(number):
            yield number


def task_02():
    limit = read_int_or("Верхняя граница", 100, 2, 100000)
    if limit is None:
        return
    print()
    print(f"Простые числа до {limit}:")
    count = 0
    for prime in primes_up_to(limit):
        print(f"{prime:>7}", end="")
        count += 1
        if count % 10 == 0:
            print()
    if count % 10 != 0:
        print()
    print(f"Всего: {count}")


def chunks(data, size):
    """Отдаёт срезы списка длиной до size по одному за итерацию."""
    for begin in range(0, len(data), size):
        yield data[begin:begin + size]


def read_number_list():
    while True:
        line = read_line("Числа через пробел (Enter — от 1 до 10): ")
        if line is None:
            return None
        if not trim(line):
            return list(range(1, 11))
        numbers = [parse_int(word) for word in line.split()]
        if None not in numbers:
            return numbers
        print("Ошибка: нужны целые числа через пробел")


def task_03():
    numbers = read_number_list()
    if numbers is None:
        return
    size = read_int_or("Размер пакета", 3, 1, 1000)
    if size is None:
        return
    print()
    for number, chunk in enumerate(chunks(numbers, size), start=1):
        print(f"Пакет {number}:" + "".join(f" {value}" for value in chunk))


class MinStdRandom:
    """Генератор minstd с явной формулой: та же последовательность, что в C++."""
    MODULUS = 2147483647

    def __init__(self, seed):
        self.state = seed % self.MODULUS or 1

    def between(self, low, high):
        self.state = self.state * 48271 % self.MODULUS
        return low + self.state % (high - low + 1)


def random_walk(low, high, step, dynamic_step, seed):
    """Бесконечный поток: каждое число отличается от предыдущего на шаг вверх или вниз."""
    random = MinStdRandom(seed)
    value = random.between(low, high)
    while True:
        yield value
        delta = random.between(1, step) if dynamic_step else step
        value += -delta if random.between(0, 1) == 0 else delta
        if value > high:
            value = high - (value - high)  # отражаемся от границ
        if value < low:
            value = low + (low - value)
        value = min(max(value, low), high)


def task_04():
    low = read_int_or("Минимум", 0, -1000000, 1000000)
    if low is None:
        return
    high = read_int_or("Максимум", 100, -1000000, 1000000)
    if high is None:
        return
    if high <= low:
        print("Максимум должен быть больше минимума")
        return
    answers = []
    for prompt, default, min_value, max_value in [
            ("Шаг", 5, 1, 1000000),
            ("Шаг: 1 — фиксированный, 2 — динамический", 1, 1, 2),
            ("Сколько чисел взять", 15, 1, 1000),
            ("Зерно генератора", 42, 1, 2147483646)]:
        value = read_int_or(prompt, default, min_value, max_value)
        if value is None:
            return
        answers.append(value)
    step, mode, count, seed = answers

    print()
    walk = random_walk(low, high, step, mode == 2, seed)
    for taken in range(1, count + 1):
        print(f"{next(walk):>8}", end="")
        if taken % 10 == 0:
            print()
    if count % 10 != 0:
        print()
    walk.close()  # поток бесконечный: просто перестаём его возобновлять
    print(f"Взято чисел: {count}, генератор остановлен на yield и закрыт")


async def make_greeting(name):
    print("  [сопрограмма] начала работу")
    text = f"Привет, {name}!"
    print("  [сопрограмма] результат готов")
    return text


async def sum_range(start, end):
    print("  [сопрограмма] считаю сумму")
    return sum(range(start, end + 1))


def task_06():
    name = read_text_or("Имя", "Мир")
    if name is None:
        return

    print()
    print("1. Вызов make_greeting: сопрограмма создана, но не запущена")
    greeting = Lazy(make_greeting(name))
    print(f"   started = {str(greeting.started).lower()}")

    print("2. Первый get() запускает сопрограмму")
    first = greeting.get()
    print(f"   результат: {first}, started = {str(greeting.started).lower()}")

    print("3. Повторный get(): сопрограмма уже завершена, значение сохранено")
    print(f"   результат: {greeting.get()}")

    print("4. Задача, к которой не обратились, не выполняется вовсе")
    unused = Lazy(sum_range(1, 100))
    print(f"   started = {str(unused.started).lower()}")


async def factorial(n):
    """n! = n * (n - 1)!: вложенная задача ждётся через await, результат — через return."""
    if n <= 1:
        print(f"  {n}! = 1")
        return 1
    result = n * await Lazy(factorial(n - 1))
    print(f"  {n}! = {result}")
    return result


def task_07():
    n = read_int_or("n (0–20)", 10, 0, 20)
    if n is None:
        return
    task = Lazy(factorial(n))
    print()
    print("Задача создана, вычисление ещё не начато")
    print("Вызываем get():")
    result = task.get()
    print(f"Ответ: {n}! = {result}")


def numbers_up_to(count):
    """Первая сопрограмма генерирует числа."""
    for i in range(1, count + 1):
        print(f"  генератор: {i}")
        yield i


async def sum_of_squares(numbers):
    """Вторая принимает их итерацией, возводит в квадрат и возвращает сумму."""
    total = 0
    for number in numbers:
        square = number * number
        total += square
        print(f"  квадрат: {number}^2 = {square}, сумма {total}")
    return total


def task_08():
    count = read_int_or("Сколько чисел", 5, 1, 1000)
    if count is None:
        return
    chain = Lazy(sum_of_squares(numbers_up_to(count)))
    print()
    print("Цепочка собрана, пока ничего не выполнялось")
    total = chain.get()
    print(f"Итог: {total}")


async def slow_square_sum(n, runs):
    runs[0] += 1
    print(f"    [сопрограмма] вычисление №{runs[0]}")
    return sum(i * i for i in range(1, n + 1))


class Recomputing:
    """Для сравнения: без кэша сопрограмма создаётся заново при каждом запросе."""

    def __init__(self, factory):
        self.factory = factory

    def get(self):
        return Lazy(self.factory()).get()


def task_09():
    n = read_int_or("n для суммы квадратов 1..n", 1000, 1, 1000000)
    if n is None:
        return

    # Lazy.get() запускает сопрограмму только при первом вызове, дальше отдаёт сохранённое
    cached_runs = [0]
    cached = Lazy(slow_square_sum(n, cached_runs))
    print()
    print("С кэшем, три вызова get():")
    for call in range(1, 4):
        print(f"  get() №{call} = {cached.get()}")

    plain_runs = [0]
    plain = Recomputing(lambda: slow_square_sum(n, plain_runs))
    print()
    print("Без кэша, три вызова get():")
    for call in range(1, 4):
        print(f"  get() №{call} = {plain.get()}")

    print()
    print(f"Вычислений с кэшем: {cached_runs[0]}, без кэша: {plain_runs[0]}")


class RestartableTask:
    """После завершения задачу можно перезапустить с новым аргументом:
    старая сопрограмма отбрасывается, создаётся новая."""

    def __init__(self, factory, argument):
        self.factory = factory
        self.task = Lazy(factory(argument))

    def get(self):
        return self.task.get()

    def finished(self):
        return self.task.started and self.task.done

    def reset(self, argument):
        if not self.finished():
            return False  # сбрасывать можно только завершённую задачу
        self.task = Lazy(self.factory(argument))
        return True


async def sum_up_to(n):
    print(f"  [сопрограмма] сумма от 1 до {n}")
    return n * (n + 1) // 2


def reset_text(done):
    return "выполнен" if done else "отклонён: задача ещё не завершена"


def task_10():
    first = read_int_or("Первое n", 10, 1, 1000000)
    if first is None:
        return
    second = read_int_or("Новое n", 100, 1, 1000000)
    if second is None:
        return

    task = RestartableTask(sum_up_to, first)
    print()
    print(f"reset до запуска: {reset_text(task.reset(second))}")
    print(f"Результат: {task.get()}")
    print(f"reset({second}): {reset_text(task.reset(second))}")
    print(f"Результат после сброса: {task.get()}")


VIRTUAL_LINES = 1000000
BUFFER_WORDS = ["данные", "ошибка", "запрос", "ответ", "кэш", "таймер", "поток"]


def virtual_buffer(line_count, counter):
    """Виртуальный буфер на миллион строк: строка создаётся, только когда её запросили."""
    for i in range(1, line_count + 1):
        counter[0] += 1
        yield f"строка {i}: {BUFFER_WORDS[i % 7]} {BUFFER_WORDS[(3 * i + 1) % 7]}"


def grep_lines(lines, needle):
    """Фильтр поверх другого генератора: пропускает строки с подстрокой."""
    for line in lines:
        if needle in line:
            yield line


def task_11():
    needle = read_text_or("Подстрока", "ошибка")
    if needle is None:
        return
    limit = read_int_or("Сколько совпадений нужно", 3, 1, 100)
    if limit is None:
        return

    print()
    produced = [0]
    found = 0
    for line in grep_lines(virtual_buffer(VIRTUAL_LINES, produced), needle):
        print(f"  {line}")
        found += 1
        if found == limit:
            break
    print(f"Найдено: {found}, прочитано строк: {produced[0]} из {VIRTUAL_LINES}")


async def timer_demo(delay, main_thread):
    start = time.monotonic()
    for ms in (delay, 2 * delay):
        await SleepFor(ms)
        thread = "главный" if threading.current_thread() is main_thread else "фоновый"
        print(f"Проснулась после паузы {ms} мс, с начала прошло ≈ {rounded_elapsed(start)} мс, "
              f"поток: {thread}")


def task_12():
    delay = read_int_or("Пауза, мс", 300, 100, 3000)
    if delay is None:
        return
    print()
    print("Сопрограмма запущена и сразу уснула")
    job = Job(timer_demo(delay, threading.current_thread()))
    print("Главный поток не заблокирован: управление вернулось из сопрограммы")
    job.wait()
    print("Сопрограмма завершилась")


class AsyncFileReader:
    """await reader.read_block(): блок читается в фоновом потоке, сопрограмма ждёт."""

    def __init__(self, file_name, block_size):
        self.file = open(file_name, "rb")
        self.block_size = block_size

    def read_sync(self):
        """Читает block_size байт и дочитывает хвост символа UTF-8, чтобы не разрезать букву."""
        block = self.file.read(self.block_size)
        while block:
            next_byte = self.file.peek(1)[:1]
            if not next_byte or next_byte[0] & 0xC0 != 0x80:
                break
            block += self.file.read(1)
        return block

    def read_block(self):
        return ReadBlock(self)

    def close(self):
        self.file.close()


class ReadBlock:
    def __init__(self, reader):
        self.reader = reader
        self.block = b""

    def __await__(self):
        yield self
        return self.block

    def suspend(self, job):
        def read():
            self.block = self.reader.read_sync()
            job.resume()
        start_background(read)


def visible(text):
    """Переводы строк и табуляции показываем видимыми символами."""
    return text.replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t")


async def read_file_by_blocks(file_name, block_size):
    try:
        reader = AsyncFileReader(file_name, block_size)
    except OSError:
        print(f"Не удалось открыть файл {file_name}")
        return
    number = total = 0
    while True:
        block = await reader.read_block()
        if not block:
            break
        number += 1
        total += len(block)
        text = block.decode("utf-8", errors="replace")
        print(f"Блок {number} ({len(block)} байт): {visible(text)}")
    reader.close()
    print(f"Прочитано блоков: {number}, байт: {total}")


def task_13():
    file_name = read_text_or("Файл", "poem.txt")
    if file_name is None:
        return
    block_size = read_int_or("Размер блока, байт", 64, 4, 4096)
    if block_size is None:
        return
    print()
    Job(read_file_by_blocks(file_name, block_size)).wait()


class WhenAll:
    """await WhenAll(tasks): сопрограмма спит, пока не завершатся все задачи группы."""

    def __init__(self, tasks):
        self.tasks = tasks
        self.remaining = len(tasks)
        self.lock = threading.Lock()

    def __await__(self):
        if self.tasks:
            yield self
        return [task.get() for task in self.tasks]

    def suspend(self, parent):
        def child_done(_):
            with self.lock:
                self.remaining -= 1
                last = self.remaining == 0
            if last:
                parent.resume()  # последняя завершившаяся задача будит родителя
        for task in self.tasks:
            Job(self.await_task(task), on_done=child_done)

    @staticmethod
    async def await_task(task):
        try:
            await task
        except Exception:
            pass  # исключение сохранено в задаче, get() пробросит его


async def download(name, ms, size):
    print(f"  {name}: старт, займёт {ms} мс")
    await SleepFor(ms)
    print(f"  {name}: готово")
    return size


async def download_all():
    start = time.monotonic()
    tasks = [Lazy(download("A", 300, 120)), Lazy(download("B", 100, 40)), Lazy(download("C", 200, 75))]
    print("Запускаем три задачи и ждём все")
    sizes = await WhenAll(tasks)
    print(f"Все задачи завершены за ≈ {rounded_elapsed(start)} мс (по очереди было бы 600 мс)")
    print(f"Результаты: A = {sizes[0]}, B = {sizes[1]}, C = {sizes[2]}, сумма {sum(sizes)}")


def task_14():
    Job(download_all()).wait()


class RateLimiter:
    """Пропускает запрос сразу, если с предыдущего прошло не меньше interval_ms,
    иначе приостанавливает сопрограмму на оставшееся время."""

    def __init__(self, interval_ms):
        self.interval = interval_ms / 1000
        self.previous = None

    def acquire(self):
        now = time.monotonic()
        wait = 0.0
        if self.previous is not None and self.previous + self.interval > now:
            wait = self.previous + self.interval - now
        self.previous = now + wait
        return SleepFor(-(-wait * 1000 // 1))  # округление вверх до миллисекунды


async def send_requests(count):
    limiter = RateLimiter(1000)
    start = time.monotonic()
    for i in range(1, count + 1):
        await limiter.acquire()
        tenths = rounded_elapsed(start) // 100
        print(f"Запрос {i} отправлен, t ≈ {tenths // 10}.{tenths % 10} с")


def task_15():
    count = read_int_or("Сколько запросов", 4, 1, 10)
    if count is None:
        return
    print()
    Job(send_requests(count)).wait()


class ThreadPool:
    """Пул потоков: await pool.schedule() ставит сопрограмму в очередь,
    и она продолжится в том потоке пула, который первым освободится."""

    def __init__(self, size):
        self.tasks = queue.Queue()
        self.local = threading.local()
        self.workers = [threading.Thread(target=self._work, args=(i,)) for i in range(1, size + 1)]
        for worker in self.workers:
            worker.start()

    def _work(self, number):
        self.local.number = number
        while True:
            resume = self.tasks.get()
            if resume is None:
                return
            resume()

    def current_worker(self):
        return getattr(self.local, "number", 0)

    def schedule(self):
        return Schedule(self)

    def close(self):
        for _ in self.workers:
            self.tasks.put(None)
        for worker in self.workers:
            worker.join()


class Schedule:
    def __init__(self, pool):
        self.pool = pool

    def __await__(self):
        yield self

    def suspend(self, job):
        self.pool.tasks.put(job.resume)


async def steps_in_pool(pool, steps):
    total = 0
    used_workers = set()
    for step in range(1, steps + 1):
        await pool.schedule()
        total += step * step
        used_workers.add(pool.current_worker())
        print(f"Шаг {step}: поток пула #{pool.current_worker()}")
        time.sleep(0.02)  # имитация работы
    print(f"Сумма квадратов: {total}, задействовано потоков пула: {len(used_workers)}")


def task_16():
    size = read_int_or("Потоков в пуле", 4, 1, 16)
    if size is None:
        return
    steps = read_int_or("Шагов", 6, 1, 50)
    if steps is None:
        return
    print()
    pool = ThreadPool(size)
    Job(steps_in_pool(pool, steps)).wait()
    pool.close()


class InvalidArgument(ValueError):
    pass


class OutOfRange(ValueError):
    pass


async def divide(a, b):
    if b == 0:
        raise RuntimeError("деление на ноль")
    return a / b


async def parse_positive(text):
    value = parse_int(text)
    if value is None:
        raise InvalidArgument(f'"{text}" — не целое число')
    if value <= 0:
        raise OutOfRange(f"{text} — не положительное число")
    return value


async def sum_positives(texts):
    """Исключение из вложенной задачи проходит через await во внешнюю."""
    total = 0
    for text in texts:
        total += await Lazy(parse_positive(text))
    return total


def show_division(a, b):
    task = Lazy(divide(a, b))
    print(f"{fmt_g(a)} / {fmt_g(b)} = ", end="")
    try:
        print(fmt_g(task.get()))
    except Exception as error:
        print(f"исключение: {error}")


def show_sum(texts):
    task = Lazy(sum_positives(texts))
    print(f"Сумма [{', '.join(texts)}]: ", end="")
    try:
        print(task.get())
    except InvalidArgument as error:
        print(f"неверный аргумент: {error}")
    except OutOfRange as error:
        print(f"вне диапазона: {error}")


def task_17():
    a = read_int_or("Делимое", 10, -1000000, 1000000)
    if a is None:
        return
    b = read_int_or("Делитель", 0, -1000000, 1000000)
    if b is None:
        return
    print()
    show_division(a, b)
    show_division(7, 2)
    show_sum(["1", "2", "3"])
    show_sum(["4", "abc", "5"])
    show_sum(["8", "-2"])


class FramePool:
    """В Python память под сопрограмму выделяет интерпретатор, переопределить её нельзя.
    Аналог: учёт «кадров» по размеру объекта сопрограммы и повторное использование
    освобождённых записей того же размера."""

    def __init__(self):
        self.free = {}
        self.allocations = self.releases = self.reused = 0

    def allocate(self, size):
        self.allocations += 1
        if self.free.get(size):
            self.free[size] -= 1
            self.reused += 1
            print(f"    [new] кадр {size} байт: блок из пула")
        else:
            print(f"    [new] кадр {size} байт: новый блок")

    def release(self, size):
        self.releases += 1
        self.free[size] = self.free.get(size, 0) + 1
        print(f"    [delete] кадр {size} байт: блок вернулся в пул")


frame_pool = FramePool()


class PooledTask:
    """Сопрограмма, создание и уничтожение которой проходит через frame_pool."""

    def __init__(self, coroutine):
        self.coroutine = coroutine
        self.size = sys.getsizeof(coroutine)
        frame_pool.allocate(self.size)

    def get(self):
        try:
            self.coroutine.send(None)
        except StopIteration as stop:
            return stop.value
        raise RuntimeError("задача ещё выполняется")

    def close(self):
        self.coroutine.close()
        frame_pool.release(self.size)


async def cube(n):
    return n * n * n


def task_18():
    count = read_int_or("Сколько сопрограмм создать по очереди", 3, 1, 20)
    if count is None:
        return
    print()
    for n in range(1, count + 1):
        print(f"  сопрограмма cube({n})")
        task = PooledTask(cube(n))
        print(f"    результат: {task.get()}")
        task.close()
    print()
    print(f"Выделений кадров: {frame_pool.allocations}, из них из пула: {frame_pool.reused}, "
          f"освобождений: {frame_pool.releases}")


class StopSource:
    """Аналог std::stop_source: флаг отмены и обработчики (stop_callback)."""

    def __init__(self):
        self.stopped = threading.Event()
        self.callbacks = []

    def stop_requested(self):
        return self.stopped.is_set()

    def add_callback(self, callback):
        self.callbacks.append(callback)

    def request_stop(self):
        self.stopped.set()
        for callback in self.callbacks:
            callback()


def count_until_stopped(token):
    """Генератор проверяет флаг отмены на каждой итерации."""
    i = 1
    while True:
        if token.stop_requested():
            print(f"  генератор: отмена перед числом {i}, выхожу")
            return
        yield i
        i += 1


def task_19():
    limit = read_int_or("После какого числа отменить", 5, 1, 1000)
    if limit is None:
        return
    print()

    source = StopSource()
    reached_limit = threading.Event()
    may_continue = threading.Event()

    def work():
        for value in count_until_stopped(source):
            print(f"  поток: получено {value}")
            if value == limit:
                reached_limit.set()
                may_continue.wait()  # ждём, пока главный поток отменит
        print("  поток: генератор завершился")

    worker = threading.Thread(target=work)
    worker.start()
    source.add_callback(lambda: print("  stop_callback: получен запрос на отмену"))

    reached_limit.wait()
    print("Главный поток: request_stop()")
    source.request_stop()
    may_continue.set()
    worker.join()


COMMANDS = {"бег": "run", "атака": "attack", "стоп": "stop", "выход": "exit"}
STATE_AFTER = {"run": "Бег", "stop": "Ожидание", "attack": "Атака"}


def character_logic():
    """Персонаж — генератор: между командами он приостановлен на yield,
    а send(команда) возобновляет его. yield отдаёт наружу текущее состояние."""
    state = "Ожидание"
    combo = 0
    while True:
        command = yield state
        if command == "exit":
            print("  персонаж уходит из игры")
            return
        if command not in STATE_AFTER:
            print("  неизвестная команда")
            continue
        if command == "attack" and state == "Ожидание":
            print("  нельзя атаковать с места: сначала бег")
            continue
        new_state = STATE_AFTER[command]
        combo = combo + 1 if new_state == "Атака" else 0
        if new_state == state and new_state != "Атака":
            print(f"  уже в состоянии «{state}»")
        elif new_state == state:
            print(f"  серия атак: {combo}")
        else:
            print(f"  {state} -> {new_state}")
        state = new_state


def task_20():
    print("Команды: бег, атака, стоп, выход")
    hero = character_logic()
    state = next(hero)  # дошёл до первого yield и ждёт команду
    while True:
        line = read_line(f"[{state}] команда: ")
        command = "exit" if line is None else COMMANDS.get(trim(line), "unknown")
        try:
            state = hero.send(command)
        except StopIteration:
            break


class EventLoop:
    """Событийный цикл: очередь готовых сопрограмм, таймеры и неблокирующий ввод-вывод."""

    def __init__(self):
        self.ready = deque()
        self.timers = []  # куча (время пробуждения, номер, сопрограмма)
        self.io_watchers = []
        self.timer_id = 0

    def schedule(self, coroutine, value=None):
        self.ready.append((coroutine, value))

    def schedule_after(self, ms, coroutine):
        heapq.heappush(self.timers, (time.monotonic() + ms / 1000, self.timer_id, coroutine))
        self.timer_id += 1

    def watch_io(self, is_ready, coroutine):
        self.io_watchers.append((is_ready, coroutine))

    def run(self):
        while self.ready or self.timers or self.io_watchers:
            self.run_ready()
            self.wake_timers()
            self.poll_io()
            self.idle_if_nothing_ready()

    def run_ready(self):
        """1. Выполняем сопрограммы, готовые в этом обороте."""
        for _ in range(len(self.ready)):
            coroutine, value = self.ready.popleft()
            try:
                awaitable = coroutine.send(value)
            except StopIteration:
                continue
            awaitable.register(self, coroutine)

    def wake_timers(self):
        """2. Сработавшие таймеры переводим в очередь готовых."""
        now = time.monotonic()
        while self.timers and self.timers[0][0] <= now:
            self.schedule(heapq.heappop(self.timers)[2])

    def poll_io(self):
        """3. Опрашиваем источники ввода-вывода."""
        waiting = []
        for is_ready, coroutine in self.io_watchers:
            if is_ready():
                self.schedule(coroutine)
            else:
                waiting.append((is_ready, coroutine))
        self.io_watchers = waiting

    def idle_if_nothing_ready(self):
        """4. Если делать нечего, спим до ближайшего таймера, но не дольше 5 мс."""
        if self.ready:
            return
        pause = 0.005
        if self.timers:
            pause = min(max(self.timers[0][0] - time.monotonic(), 0), pause)
        if pause > 0:
            time.sleep(pause)


class AsyncSleep:
    """Асинхронная пауза: сопрограмма встаёт в таймеры цикла, поток не блокируется."""

    def __init__(self, ms):
        self.ms = ms

    def __await__(self):
        yield self

    def register(self, loop, coroutine):
        loop.schedule_after(self.ms, coroutine)


class YieldNow:
    """Уступить очередь другим готовым задачам."""

    def __await__(self):
        yield self

    def register(self, loop, coroutine):
        loop.schedule(coroutine)


class MockSocket:
    """Имитация неблокирующего сокета: данные «приходят» из фонового потока."""

    def __init__(self):
        self.data_ready = threading.Event()
        self.buffer = ""
        self.sender = None

    def receive_later(self, data, ms):
        def send():
            time.sleep(ms / 1000)
            self.buffer = data
            self.data_ready.set()
        self.sender = threading.Thread(target=send)
        self.sender.start()

    def async_read(self):
        return SocketRead(self)

    def close(self):
        self.sender.join()


class SocketRead:
    def __init__(self, socket):
        self.socket = socket

    def __await__(self):
        if not self.socket.data_ready.is_set():
            yield self
        self.socket.data_ready.clear()
        return self.socket.buffer

    def register(self, loop, coroutine):
        loop.watch_io(self.socket.data_ready.is_set, coroutine)


async def compute_heavy_step(worker_id):
    print(f"[Worker {worker_id}] начало вычислений")
    await AsyncSleep(300)
    print(f"[Worker {worker_id}] промежуточный шаг завершён")
    await YieldNow()
    await AsyncSleep(200)
    return worker_id * 100


async def network_client(socket):
    print("[NetClient] жду ответ сервера (без блокировки)")
    response = await socket.async_read()
    print(f'[NetClient] получены данные: "{response}"')


async def orchestrator():
    print("[Orchestrator] запуск дочерней задачи")
    result = await compute_heavy_step(42)
    print(f"[Orchestrator] результат дочерней задачи: {result}")


async def heartbeat():
    for i in range(1, 4):
        print(f"[Heartbeat] тик {i}")
        await AsyncSleep(200)


def task_21():
    loop = EventLoop()
    socket = MockSocket()
    socket.receive_later("HTTP/1.1 200 OK {status: 'ready'}", 450)

    # Три независимые задачи в одном потоке
    for coroutine in (orchestrator(), network_client(socket), heartbeat()):
        loop.schedule(coroutine)

    print("=== Запуск событийного цикла ===")
    start = time.monotonic()
    loop.run()
    print(f"=== Все задачи завершены за ≈ {rounded_elapsed(start)} мс "
          f"(последовательно было бы ≈ 1550 мс) ===")
    socket.close()


TASKS = {
    "1": ("Генератор арифметической прогрессии", task_01),
    "2": ("Фильтрация простых чисел", task_02),
    "3": ("Пакетная обработка данных", task_03),
    "4": ("Генератор случайных чисел", task_04),
    "6": ("Простейший ленивый тип", task_06),
    "7": ("Отложенное вычисление факториала", task_07),
    "8": ("Цепочка вычислений", task_08),
    "9": ("Кэширование результатов", task_09),
    "10": ("Сопрограмма сброса состояния", task_10),
    "11": ("Ленивый поиск в текстовом потоке", task_11),
    "12": ("Кастомный таймер", task_12),
    "13": ("Асинхронное чтение файла по частям", task_13),
    "14": ("Ожидание завершения группы задач", task_14),
    "15": ("Ограничение частоты запросов", task_15),
    "16": ("Простейший пул потоков для сопрограмм", task_16),
    "17": ("Перехват и проброс исключений", task_17),
    "18": ("Кастомный аллокатор памяти", task_18),
    "19": ("Асинхронный генератор с поддержкой отмены", task_19),
    "20": ("Конечный автомат на основе сопрограмм", task_20),
    "21": ("Мини-фреймворк событийного цикла", task_21),
}


def main():
    while True:
        print("\n" + "=" * 45)
        for number, (title, _) in TASKS.items():
            print(f"{number:>2}. {title}")
        print(" 0. Выход")
        print("=" * 45)

        line = read_line("Номер задачи -> ")
        if line is None:
            break  # ввод закрыт: просто завершаем программу
        choice = parse_int(line)
        if choice == 0:
            break
        print()
        if choice is not None and str(choice) in TASKS:
            TASKS[str(choice)][1]()
        else:
            print("Нет такой задачи")


if __name__ == "__main__":
    main()
