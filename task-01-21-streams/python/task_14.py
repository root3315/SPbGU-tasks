import math
import os
import re
import struct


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

SURNAME_SIZE = 40
STUDENTS_FILE = "students.dat"
# Та же раскладка байт, что у struct Student в C++:
# char surname[40], int group, 4 байта выравнивания, double avgScore — всего 56 байт
STUDENT_FORMAT = struct.Struct("<40si4xd")

def pack_student(surname, group, avg_score):
    data = surname.encode("utf-8")[:SURNAME_SIZE - 1]
    return STUDENT_FORMAT.pack(data, group, avg_score)  # pack дополняет строку нулями

def read_student():
    """Ввод одной записи с клавиатуры; None — ввод закрыт."""
    max_length = 19  # 19 русских букв = 38 байт, плюс '\0'
    while True:
        surname = read_line("  Фамилия: ")
        if surname is None:
            return None
        surname = trim(surname)
        if 0 < len(surname) <= max_length and len(surname.encode("utf-8")) < SURNAME_SIZE:
            break
        print(f"Ошибка: фамилия должна содержать от 1 до {max_length} символов")
    group = read_int("  Номер группы: ", 1, 999999)
    if group is None:
        return None
    avg_score = read_float("  Средний балл: ", 0, 5)
    if avg_score is None:
        return None
    return pack_student(surname, group, avg_score)

def count_student_records():
    """Записей в файле = размер файла / размер одной записи."""
    try:
        return os.path.getsize(STUDENTS_FILE) // STUDENT_FORMAT.size
    except OSError:
        return 0


def task_14():
    print(f"Записей в файле: {count_student_records()}")
    print("Новый студент")
    record = read_student()
    if record is None:
        return

    try:
        with open(STUDENTS_FILE, "ab") as out_file:  # "a" — запись всегда в конец
            out_file.write(record)
    except OSError:
        print(f"Не удалось открыть файл {STUDENTS_FILE}")
        return
    print()
    print(f"Запись добавлена, теперь записей: {count_student_records()}")

if __name__ == "__main__":
    task_14()
