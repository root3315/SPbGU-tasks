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

def read_file_line(line):
    """Строка файла без перевода строки в конце."""
    return line[:-1] if line.endswith("\n") else line

def trim(text):
    return text.strip(" \t")

FLOAT_PATTERN = re.compile(r"[+-]?([0-9]+\.?[0-9]*|\.[0-9]+)([eE][+-]?[0-9]+)?")


def parse_float(text):
    """Вещественное число, как его читает поток >> double."""
    text = text.strip(WHITESPACE)
    if not FLOAT_PATTERN.fullmatch(text):
        return None
    value = float(text)
    return value if math.isfinite(value) else None

def read_file_name(prompt, default_name):
    """Имя файла; пустой ввод — имя по умолчанию."""
    name = read_line(f"{prompt} (Enter — {default_name}): ")
    if name is None:
        return None
    return trim(name) or default_name

def parse_student_score(line):
    """Разбор строки "Фамилия,Группа,Балл"; None, если формат неверный."""
    parts = line.split(",", 2)
    if len(parts) != 3:
        return None
    surname, group = trim(parts[0]), trim(parts[1])
    score = parse_float(parts[2])
    if not surname or not group or score is None:
        return None
    return surname, group, score


def task_11():
    file_name = read_file_name("Файл со студентами", "students.txt")
    if file_name is None:
        return
    try:
        with open(file_name, encoding="utf-8") as in_file:
            lines = [read_file_line(line) for line in in_file]
    except OSError:
        print(f"Не удалось открыть файл {file_name}")
        return

    students = []
    groups = {}
    for number, line in enumerate(lines, start=1):
        student = parse_student_score(line)
        if student:
            students.append(student)
            total, count = groups.get(student[1], (0.0, 0))
            groups[student[1]] = (total + student[2], count + 1)
        elif trim(line):
            print(f"Строка {number} пропущена: {line}")
    if not students:
        print("В файле нет записей")
        return

    print("-" * 42)
    print(f"{'№':<4}{'Фамилия':<20}{'Группа':<10}{'Балл':>8}")
    print("-" * 42)
    for number, (surname, group, score) in enumerate(students, start=1):
        print(f"{number:<4}{surname:<20}{group:<10}{score:>8.2f}")
    print("-" * 42)
    print()

    print(f"{'Группа':<14}{'Студентов':>10}{'Средний балл':>16}")
    for group in sorted(groups):
        total, count = groups[group]
        print(f"{group:<14}{count:>10}{total / count:>16.2f}")
    overall = sum(student[2] for student in students) / len(students)
    print(f"{'Все':<14}{len(students):>10}{overall:>16.2f}")

if __name__ == "__main__":
    task_11()
