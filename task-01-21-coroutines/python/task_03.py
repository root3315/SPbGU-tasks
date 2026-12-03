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


if __name__ == "__main__":
    task_03()
