import queue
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


if __name__ == "__main__":
    task_16()
