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


if __name__ == "__main__":
    task_02()
