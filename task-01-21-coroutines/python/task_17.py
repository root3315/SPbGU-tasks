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


if __name__ == "__main__":
    task_17()
