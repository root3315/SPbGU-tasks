import re
import sys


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


if __name__ == "__main__":
    task_18()
