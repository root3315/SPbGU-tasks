import re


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


if __name__ == "__main__":
    task_07()
