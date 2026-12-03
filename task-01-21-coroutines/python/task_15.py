import re
import threading
import time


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


if __name__ == "__main__":
    task_15()
