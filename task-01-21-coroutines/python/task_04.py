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


if __name__ == "__main__":
    task_04()
