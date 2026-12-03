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

def unpack_student(record):
    data, group, avg_score = STUDENT_FORMAT.unpack(record)
    surname = data.split(b"\0", 1)[0].decode("utf-8", errors="replace")
    return surname, group, avg_score

def print_student_header():
    print(f"{'№':<4}{'Фамилия':<20}{'Группа':>8}{'Балл':>8}")
    print("-" * 40)

def print_student_row(number, record):
    surname, group, avg_score = unpack_student(record)
    print(f"{number:<4}{surname:<20}{group:>8}{avg_score:>8.2f}")

def read_student_at(file, index):
    file.seek(index * STUDENT_FORMAT.size)  # аналог seekg
    return file.read(STUDENT_FORMAT.size)


def write_student_at(file, index, record):
    file.seek(index * STUDENT_FORMAT.size)  # аналог seekp
    file.write(record)
    file.flush()


def task_15():
    try:
        file = open(STUDENTS_FILE, "r+b")  # чтение и запись без очистки файла
    except OSError:
        print(f"Не удалось открыть файл {STUDENTS_FILE} (сначала запустите задачу 12)")
        return
    with file:
        file.seek(0, os.SEEK_END)
        count = file.tell() // STUDENT_FORMAT.size
        if count == 0:
            print("В файле нет записей")
            return
        print(f"Записей в файле: {count}")

        number = read_int("Номер записи: ", 1, count)
        if number is None:
            return
        index = number - 1
        record = read_student_at(file, index)
        print()
        print(f"Запись {number} (смещение {index * STUDENT_FORMAT.size} байт):")
        print_student_header()
        print_student_row(number, record)

        print()
        avg_score = read_float("Новый средний балл: ", 0, 5)
        if avg_score is None:
            return
        data, group, _ = STUDENT_FORMAT.unpack(record)
        write_student_at(file, index, STUDENT_FORMAT.pack(data, group, avg_score))

        check = read_student_at(file, index)  # контрольное чтение той же позиции
        print()
        print("После изменения:")
        print_student_header()
        print_student_row(number, check)

if __name__ == "__main__":
    task_15()
