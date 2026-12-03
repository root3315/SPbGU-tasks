import math
import re


WHITESPACE = " \t\n\v\f\r"  # те же символы, что пропускает оператор >> в C++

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
    text = text.strip(WHITESPACE)
    if not INT_PATTERN.fullmatch(text):
        return None
    value = int(text)
    return value if INT_MIN <= value <= INT_MAX else None

FLOAT_PATTERN = re.compile(r"[+-]?([0-9]+\.?[0-9]*|\.[0-9]+)([eE][+-]?[0-9]+)?")


def parse_float(text):
    """Вещественное число, как его читает поток >> double."""
    text = text.strip(WHITESPACE)
    if not FLOAT_PATTERN.fullmatch(text):
        return None
    value = float(text)
    return value if math.isfinite(value) else None

def fmt_g(value):
    """Вывод double так же, как cout << value без настроек (формат %g)."""
    return f"{value:g}"

def read_int(prompt, min_value, max_value):
    """Запрашивает целое число из диапазона, пока не введут верно; None — ввод закрыт."""
    while True:
        line = read_line(prompt)
        if line is None:
            return None
        value = parse_int(line)
        if value is not None and min_value <= value <= max_value:
            return value
        print(f"Ошибка: нужно целое число от {min_value} до {max_value}")

def read_float(prompt, min_value, max_value):
    while True:
        line = read_line(prompt)
        if line is None:
            return None
        value = parse_float(line)
        if value is not None and min_value <= value <= max_value:
            return value
        print(f"Ошибка: нужно число от {fmt_g(min_value)} до {fmt_g(max_value)}")

PERSON_NAME_WIDTH = 20
PERSON_AGE_WIDTH = 10
PERSON_HEIGHT_WIDTH = 12


def person_border():
    return f"+{'-' * PERSON_NAME_WIDTH}+{'-' * PERSON_AGE_WIDTH}+{'-' * PERSON_HEIGHT_WIDTH}+"


def task_01():
    while True:
        name = read_line("Имя: ")
        if name is None:
            return
        name = trim(name)
        if 0 < len(name) <= PERSON_NAME_WIDTH:
            break
        print(f"Ошибка: имя должно содержать от 1 до {PERSON_NAME_WIDTH} символов")

    age = read_int("Возраст (полных лет): ", 0, 150)
    if age is None:
        return
    height = read_float("Рост (см): ", 30, 300)
    if height is None:
        return

    # Аналог setw + right: ширина поля и выравнивание ">" в f-строке
    print()
    print(person_border())
    print(f"|{'Имя':>{PERSON_NAME_WIDTH}}|{'Возраст':>{PERSON_AGE_WIDTH}}|{'Рост, см':>{PERSON_HEIGHT_WIDTH}}|")
    print(person_border())
    print(f"|{name:>{PERSON_NAME_WIDTH}}|{age:>{PERSON_AGE_WIDTH}}|{height:>{PERSON_HEIGHT_WIDTH}.1f}|")
    print(person_border())

if __name__ == "__main__":
    task_01()
