import math
import re
from datetime import datetime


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

LOG_FILE = "operations.log"


def format_operation(moment, code, amount):
    """Дата, код операции и сумма собираются в одну строку."""
    return f"{moment:%d.%m.%Y %H:%M:%S} | операция {code:04d} | сумма {amount:12.2f} руб."


def read_amount():
    while True:
        line = read_line("Сумма: ")
        if line is None:
            return None
        amount = parse_float(line)
        if amount is not None and amount > 0:
            return amount
        print("Ошибка: сумма должна быть положительным числом")


def task_19():
    try:
        log_file = open(LOG_FILE, "a", encoding="utf-8")  # "a" — дописываем в конец лога
    except OSError:
        print(f"Не удалось открыть файл {LOG_FILE}")
        return

    written = 0
    with log_file:
        while True:
            code = read_int("Код операции (0 — конец): ", 0, 9999)
            if code is None or code == 0:
                break
            amount = read_amount()
            if amount is None:
                break
            entry = format_operation(datetime.now(), code, amount)
            log_file.write(entry + "\n")
            written += 1
            print(f"В лог: {entry}")
    print(f"Записано операций: {written} (файл {LOG_FILE})")

if __name__ == "__main__":
    task_19()
