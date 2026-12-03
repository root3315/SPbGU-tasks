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


if __name__ == "__main__":
    task_01()
