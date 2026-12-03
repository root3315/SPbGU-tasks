import math
import os
import re
import struct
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

def read_file_line(line):
    """Строка файла без перевода строки в конце."""
    return line[:-1] if line.endswith("\n") else line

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

def read_file_name(prompt, default_name):
    """Имя файла; пустой ввод — имя по умолчанию."""
    name = read_line(f"{prompt} (Enter — {default_name}): ")
    if name is None:
        return None
    return trim(name) or default_name

SURNAME_SIZE = 40
STUDENTS_FILE = "students.dat"
# Та же раскладка байт, что у struct Student в C++:
# char surname[40], int group, 4 байта выравнивания, double avgScore — всего 56 байт
STUDENT_FORMAT = struct.Struct("<40si4xd")

def pack_student(surname, group, avg_score):
    data = surname.encode("utf-8")[:SURNAME_SIZE - 1]
    return STUDENT_FORMAT.pack(data, group, avg_score)  # pack дополняет строку нулями

def unpack_student(record):
    data, group, avg_score = STUDENT_FORMAT.unpack(record)
    surname = data.split(b"\0", 1)[0].decode("utf-8", errors="replace")
    return surname, group, avg_score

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

def print_student_header():
    print(f"{'№':<4}{'Фамилия':<20}{'Группа':>8}{'Балл':>8}")
    print("-" * 40)

def print_student_row(number, record):
    surname, group, avg_score = unpack_student(record)
    print(f"{number:<4}{surname:<20}{group:>8}{avg_score:>8.2f}")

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

TABLE_SIZE = 10
TABLE_CELL = 5


def print_table_separator():
    # Аналог setfill('-'): поле заполняется заданным символом
    print(f"{'':{TABLE_CELL}}-+{'':-<{TABLE_SIZE * TABLE_CELL}}")


def task_02():
    print(f"Таблица умножения от 1 до {TABLE_SIZE}")
    print()
    print(f"{'x':>{TABLE_CELL}} |" + "".join(f"{j:>{TABLE_CELL}}" for j in range(1, TABLE_SIZE + 1)))
    print_table_separator()
    for i in range(1, TABLE_SIZE + 1):
        row = "".join(f"{i * j:>{TABLE_CELL}}" for j in range(1, TABLE_SIZE + 1))
        print(f"{i:>{TABLE_CELL}} |{row}")
    print_table_separator()

    print()
    print("Квадраты с ведущими нулями:")
    for i in range(1, TABLE_SIZE + 1):
        print(f"{i:>2} x {i:>2} = {i * i:0>3}")

EQUATION_EPS = 1e-12


def read_coefficient(name):
    while True:
        line = read_line(f"Коэффициент {name}: ")
        if line is None:
            return None
        value = parse_float(line)
        if value is not None:
            return value
        print("Ошибка: нужно число")


def without_negative_zero(value):
    """Убирает "-0.0000", когда результат равен нулю."""
    return 0.0 if value == 0.0 else value


def solve_linear(b, c):
    print("a = 0, уравнение линейное: bx + c = 0")
    if abs(b) < EQUATION_EPS:
        print("Решение — любое число" if abs(c) < EQUATION_EPS else "Решений нет")
        return
    print(f"x = {without_negative_zero(-c / b):.4f}")


def solve_quadratic(a, b, c):
    d = b * b - 4 * a * c
    print(f"Дискриминант D = {without_negative_zero(d):.4f}")
    if d > EQUATION_EPS:
        sqrt_d = math.sqrt(d)
        print("D > 0, два действительных корня")
        print(f"x1 = {without_negative_zero((-b + sqrt_d) / (2 * a)):.4f}")
        print(f"x2 = {without_negative_zero((-b - sqrt_d) / (2 * a)):.4f}")
    elif d >= -EQUATION_EPS:
        print("D = 0, один корень")
        print(f"x = {without_negative_zero(-b / (2 * a)):.4f}")
    else:
        re_part = without_negative_zero(-b / (2 * a))
        im_part = math.sqrt(-d) / (2 * abs(a))
        print("D < 0, действительных корней нет, комплексные корни:")
        print(f"x1 = {re_part:.4f} + {im_part:.4f}i")
        print(f"x2 = {re_part:.4f} - {im_part:.4f}i")


def task_03():
    print("Уравнение ax^2 + bx + c = 0")
    coefficients = []
    for name in "abc":
        value = read_coefficient(name)
        if value is None:
            return
        coefficients.append(value)
    a, b, c = coefficients

    # Аналог fixed + setprecision(4): формат ".4f"
    print()
    print(f"{a:.4f}x^2 + ({b:.4f})x + ({c:.4f}) = 0")
    if abs(a) < EQUATION_EPS:
        solve_linear(b, c)
    else:
        solve_quadratic(a, b, c)

class WordReader:
    """Читает ввод по словам, как cin >>: строка запрашивается, только когда слова кончились."""

    def __init__(self):
        self.words = []

    def next_word(self):
        while not self.words:
            try:
                line = input()
            except EOFError:
                return None
            self.words = line.split()
        return self.words.pop(0)

    def ignore_line(self):
        """Аналог cin.ignore(..., '\\n'): остаток строки выбрасывается."""
        self.words = []


def task_04():
    print("Вводите целые числа через пробел или Enter.")
    print("Буквы, дробь или слишком большое число останавливают ввод.")

    reader = WordReader()
    numbers = []
    while True:
        print(f"Число #{len(numbers) + 1}: ", end="", flush=True)
        word = reader.next_word()
        if word is None:
            print()
            break
        value = parse_int(word)
        if value is not None:
            numbers.append(value)
            continue

        # В Python нет флагов потока: ошибку сообщает parse_int, а сброс — это ignore_line
        print("Ошибка ввода: cin.fail() = 1")
        reader.ignore_line()
        print("Сброс: cin.clear() и cin.ignore(), cin.good() = 1")
        answer = read_line("Продолжить ввод? (y/n): ")
        if answer is None or trim(answer) not in ("y", "Y"):
            break

    print()
    print(f"Введено чисел: {len(numbers)}")
    if numbers:
        print("Числа: " + " ".join(str(number) for number in numbers))
        print(f"Сумма: {sum(numbers)}")

VOWEL_LETTERS = "аеёиоуыэюяaeiouy"
CONSONANT_LETTERS = "бвгджзйклмнпрстфхцчшщbcdfghjklmnpqrstvwxz"


def to_lower_letter(char):
    if "A" <= char <= "Z" or "А" <= char <= "Я":
        return chr(ord(char) + 32)
    return "ё" if char == "Ё" else char


def task_05():
    text = read_line("Введите строку:\n")
    if text is None:
        return

    words = vowels = consonants = 0
    inside_word = False
    for char in text:
        if char in WHITESPACE:
            inside_word = False
        elif not inside_word:
            inside_word = True
            words += 1

        lower = to_lower_letter(char)
        if lower in VOWEL_LETTERS:
            vowels += 1
        elif lower in CONSONANT_LETTERS:
            consonants += 1

    print()
    print(f"Символов:  {len(text)}")
    print(f"Слов:      {words}")
    print(f"Гласных:   {vowels}")
    print(f"Согласных: {consonants}")

LINES_FILE = "lines.txt"
LINES_COUNT = 5


def task_06():
    try:
        out_file = open(LINES_FILE, "w", encoding="utf-8")
    except OSError:
        print(f"Не удалось создать файл {LINES_FILE}")
        return
    with out_file:
        print(f"Введите {LINES_COUNT} строк")
        for i in range(1, LINES_COUNT + 1):
            line = read_line(f"Строка {i}: ")
            if line is None:
                break
            out_file.write(line + "\n")

    try:
        in_file = open(LINES_FILE, encoding="utf-8")
    except OSError:
        print(f"Не удалось открыть файл {LINES_FILE}")
        return
    with in_file:
        print()
        print(f"Содержимое файла {LINES_FILE}:")
        for number, line in enumerate(in_file, start=1):
            print(f"{number:>3}. {read_file_line(line)}")

def task_07():
    file_name = read_file_name("Файл с числами", "numbers.txt")
    if file_name is None:
        return
    try:
        with open(file_name, encoding="utf-8") as in_file:
            words = in_file.read().split()
    except OSError:
        print(f"Не удалось открыть файл {file_name}")
        return

    numbers = []
    for word in words:
        value = parse_int(word)
        if value is None:
            print(f"Пропущено не целое число: {word}")
        else:
            numbers.append(value)

    if not numbers:
        print("В файле нет целых чисел")
        return
    print(f"Чисел:    {len(numbers)}")
    print(f"Сумма:    {sum(numbers)}")
    print(f"Минимум:  {min(numbers)}")
    print(f"Максимум: {max(numbers)}")

def task_08():
    file_name = read_file_name("Файл", "text.txt")
    if file_name is None:
        return
    try:
        with open(file_name, "rb") as in_file:  # байты как есть, без замены \r\n
            data = in_file.read()
    except OSError:
        print(f"Не удалось открыть файл {file_name}")
        return

    lines = data.count(b"\n")  # как в wc: строка — это перевод строки
    words = len(data.split())
    chars = sum(1 for byte in data if byte & 0xC0 != 0x80)  # байты продолжения UTF-8 не считаем

    print(f"Строк:    {lines}")
    print(f"Слов:     {words}")
    print(f"Символов: {chars}")
    print(f"Байт:     {len(data)}")
    print()
    print(f"Как в wc:{lines:>8}{words:>8}{len(data):>8} {file_name}")

def task_09():
    in_name = read_file_name("Исходный файл", "input.txt")
    if in_name is None:
        return
    try:
        with open(in_name, encoding="utf-8") as in_file:
            lines = [read_file_line(line) for line in in_file]
    except OSError:
        print(f"Не удалось открыть файл {in_name}")
        return
    out_name = read_file_name("Новый файл", "filtered.txt")
    if out_name is None:
        return
    while True:
        keyword = read_line("Ключевое слово: ")
        if keyword is None:
            return
        keyword = trim(keyword)
        if keyword:
            break
        print("Ошибка: ключевое слово не может быть пустым")

    try:
        out_file = open(out_name, "w", encoding="utf-8")
    except OSError:
        print(f"Не удалось создать файл {out_name}")
        return
    found = 0
    print()
    print(f'Строки со словом "{keyword}":')
    with out_file:
        for number, line in enumerate(lines, start=1):
            if keyword in line:
                out_file.write(line + "\n")
                found += 1
                print(f"{number:>4}: {line}")
    print(f"Просмотрено строк: {len(lines)}, записано в {out_name}: {found}")

def is_word_char(char):
    """Латинская буква, цифра, '_' или буква кириллицы."""
    return (char.isascii() and (char.isalnum() or char == "_")) or "Ѐ" <= char <= "ӿ"


def replace_word(line, old, new):
    """Заменяет все вхождения слова целиком; возвращает строку и число замен."""
    replaced = 0
    pos = line.find(old)
    while pos != -1:
        end = pos + len(old)
        before_ok = pos == 0 or not is_word_char(line[pos - 1])
        after_ok = end == len(line) or not is_word_char(line[end])
        if before_ok and after_ok:
            line = line[:pos] + new + line[end:]
            replaced += 1
            pos = line.find(old, pos + len(new))
        else:
            pos = line.find(old, pos + 1)  # это часть другого слова
    return line, replaced


def read_word(prompt):
    while True:
        word = read_line(prompt)
        if word is None:
            return None
        word = trim(word)
        if word:
            return word
        print("Ошибка: слово не может быть пустым")


def task_10():
    in_name = read_file_name("Исходный файл", "text.txt")
    if in_name is None:
        return
    try:
        with open(in_name, encoding="utf-8") as in_file:
            lines = [read_file_line(line) for line in in_file]
    except OSError:
        print(f"Не удалось открыть файл {in_name}")
        return
    out_name = read_file_name("Новый файл", "result.txt")
    if out_name is None:
        return
    old = read_word("Какое слово заменить: ")
    if old is None:
        return
    new = read_word("На что заменить: ")
    if new is None:
        return

    try:
        out_file = open(out_name, "w", encoding="utf-8")
    except OSError:
        print(f"Не удалось создать файл {out_name}")
        return
    total = 0
    with out_file:
        for line in lines:
            line, replaced = replace_word(line, old, new)
            total += replaced
            out_file.write(line + "\n")
    print()
    print(f"Замен: {total}, результат записан в {out_name}")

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

STUDENTS_COUNT = 5


def task_12():
    records = []
    for i in range(1, STUDENTS_COUNT + 1):
        print(f"Студент {i}")
        record = read_student()
        if record is None:
            return
        records.append(record)

    try:
        with open(STUDENTS_FILE, "wb") as out_file:  # "b" — байты без преобразований
            out_file.write(b"".join(records))
    except OSError:
        print(f"Не удалось создать файл {STUDENTS_FILE}")
        return
    size = STUDENT_FORMAT.size
    print()
    print(f"Записано {STUDENTS_COUNT} записей в {STUDENTS_FILE} "
          f"({size} байт каждая, всего {size * STUDENTS_COUNT} байт)")

def task_13():
    try:
        in_file = open(STUDENTS_FILE, "rb")
    except OSError:
        print(f"Не удалось открыть файл {STUDENTS_FILE} (сначала запустите задачу 12)")
        return

    print_student_header()
    count = 0
    with in_file:
        while True:
            record = in_file.read(STUDENT_FORMAT.size)  # ровно одна запись
            if len(record) < STUDENT_FORMAT.size:
                break
            count += 1
            print_student_row(count, record)
    if record:
        print(f"В конце файла {len(record)} лишних байт")
    print(f"Прочитано записей: {count}")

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

INTS_FILE = "numbers.dat"
INT_FORMAT = struct.Struct("<i")  # int в C++ — 4 байта


def create_ints_file():
    with open(INTS_FILE, "wb") as out_file:
        for i in range(1, 11):
            out_file.write(INT_FORMAT.pack(i * 10))


def task_16():
    if not os.path.exists(INTS_FILE):
        print(f"Файла {INTS_FILE} нет, создаётся пример: 10 20 ... 100")
        try:
            create_ints_file()
        except OSError:
            print("Не удалось создать файл")
            return
    try:
        file = open(INTS_FILE, "r+b")
    except OSError:
        print(f"Не удалось открыть файл {INTS_FILE}")
        return

    with file:
        # Размер файла: переходим в конец (seek) и спрашиваем позицию (tell)
        file.seek(0, os.SEEK_END)
        size = file.tell()
        count = size // INT_FORMAT.size
        print(f"Размер файла: {size} байт, чисел: {count}")
        if count == 0:
            return

        reversed_numbers = []
        for i in range(count - 1, -1, -1):
            file.seek(i * INT_FORMAT.size)
            reversed_numbers.append(INT_FORMAT.unpack(file.read(INT_FORMAT.size))[0])
        print("Было:  " + " ".join(str(n) for n in reversed(reversed_numbers)))

        file.seek(0)
        file.write(b"".join(INT_FORMAT.pack(n) for n in reversed_numbers))
        file.flush()

        file.seek(0)
        data = file.read(count * INT_FORMAT.size)
        check = [value for (value,) in INT_FORMAT.iter_unpack(data)]
        print("Стало: " + " ".join(str(n) for n in check))

def task_17():
    line = read_line("Введите числа через пробел:\n")
    if line is None:
        return

    total = 0.0
    count = 0
    for word in line.split():  # аналог istringstream >> word
        value = parse_float(word)
        if value is None:
            print(f"Пропущено не число: {word}")
        else:
            total += value
            count += 1

    if count == 0:
        print("Чисел нет")
        return
    print(f"Чисел:   {count}")
    print(f"Сумма:   {fmt_g(total)}")
    print(f"Среднее: {total / count:.3f}")

def split_tokens(line, delimiter):
    """Делит строку по разделителю так же, как getline(stream, token, delimiter)."""
    tokens = line.split(delimiter)
    if tokens[-1] == "":
        tokens.pop()  # getline не выдаёт пустой токен после последнего разделителя
    return [trim(token) for token in tokens]


def print_person_record(line):
    tokens = split_tokens(line, ";")
    if len(tokens) != 3:
        print(f"Ошибка: нужно 3 поля, найдено {len(tokens)}")
        return
    age = parse_int(tokens[1])
    if age is None or not 0 <= age <= 150:
        print(f'Ошибка: возраст "{tokens[1]}" не число от 0 до 150')
        return
    print(f"  Имя:     {tokens[0]}")
    print(f"  Возраст: {age}")
    print(f"  Город:   {tokens[2]}")


def task_18():
    print("Строки вида Имя;Возраст;Город, пустая строка — конец")
    while True:
        line = read_line("> ")
        if line is None or not trim(line):
            break
        print_person_record(line)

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

def check_octet(octet):
    """Причина ошибки или None, если октет верный."""
    if not 1 <= len(octet) <= 3:
        return f'часть "{octet}" должна содержать от 1 до 3 цифр'
    if not all("0" <= char <= "9" for char in octet):
        return f'часть "{octet}" содержит не цифру'
    if len(octet) > 1 and octet[0] == "0":
        return f'часть "{octet}" начинается с нуля'
    if int(octet) > 255:
        return f"часть {octet} больше 255"
    return None


def check_ip(ip):
    if ip.count(".") != 3:
        return "нужно 4 числа через точку"
    for octet in ip.split("."):
        reason = check_octet(octet)
        if reason:
            return reason
    return None


def print_ip_check(ip):
    reason = check_ip(ip)
    print(f"{ip:<18}" + ("корректный" if reason is None else f"ошибка: {reason}"))


def task_20():
    print("Примеры:")
    for ip in ["192.168.1.1", "0.0.0.0", "255.255.255.255", "256.1.1.1",
               "192.168.1", "192.168.01.1", "10.0.0.a", "1.2.3.4."]:
        print_ip_check(ip)

    print()
    print("Свои адреса, пустая строка — конец")
    while True:
        line = read_line("> ")
        if line is None or not trim(line):
            break
        print_ip_check(trim(line))

def parse_product(line):
    """Разбор строки "артикул;название;цена;количество"; None, если формат неверный."""
    parts = line.split(";", 3)
    if len(parts) != 4:
        return None
    article, name = trim(parts[0]), trim(parts[1])
    price, quantity = parse_float(parts[2]), parse_int(parts[3])
    if not article or price is None or quantity is None or price < 0 or quantity < 0:
        return None
    return article, name, price, quantity


def task_21():
    in_name = read_file_name("База товаров", "products.txt")
    if in_name is None:
        return
    try:
        with open(in_name, encoding="utf-8") as in_file:
            lines = [read_file_line(line) for line in in_file]
    except OSError:
        print(f"Не удалось открыть файл {in_name}")
        return

    products = []
    for number, line in enumerate(lines, start=1):
        product = parse_product(line)
        if product:
            products.append(product)
        elif trim(line):
            print(f"Строка {number} пропущена: {line}")
    print(f"Загружено товаров: {len(products)}")
    if not products:
        return

    threshold = read_float("Пороговая цена: ", 0, 1e9)
    if threshold is None:
        return
    out_name = read_file_name("Файл отчёта", "filtered_report.txt")
    if out_name is None:
        return

    # Отчёт собирается в список строк — аналог ostringstream
    double_line, single_line = "=" * 80, "-" * 80
    report = [double_line, f"ТОВАРЫ ДОРОЖЕ {threshold:.2f}", double_line,
              f"{'Артикул':<12}{'Наименование':<30}{'Цена':>12}{'Кол-во':>10}{'Сумма':>16}",
              single_line]
    found = 0
    total_value = 0.0
    for article, name, price, quantity in products:
        if price <= threshold:
            continue
        value = price * quantity
        total_value += value
        found += 1
        report.append(f"{article:<12}{name:<30}{price:>12.2f}{quantity:>10}{value:>16.2f}")
    report.append(single_line)
    if found == 0:
        report.append("Таких товаров нет")
    else:
        report.append(f"Найдено позиций: {found}")
        report.append(f"Общая стоимость: {total_value:.2f}")
    report.append(double_line)
    text = "\n".join(report) + "\n"

    try:
        with open(out_name, "w", encoding="utf-8") as out_file:
            out_file.write(text)
    except OSError:
        print(f"Не удалось создать файл {out_name}")
        return
    print()
    print(f"Отчёт записан в {out_name}:")
    print()
    print(text, end="")

TASKS = {
    "1": ("Табличный вывод личных данных", task_01),
    "2": ("Форматированная таблица умножения", task_02),
    "3": ("Точность вещественных чисел", task_03),
    "4": ("Обработка сбоев ввода", task_04),
    "5": ("Анализ строки с пробелами", task_05),
    "6": ("Построчная запись и чтение", task_06),
    "7": ("Статистика числового файла", task_07),
    "8": ("Аналог утилиты wc", task_08),
    "9": ("Фильтрация строк по ключевому слову", task_09),
    "10": ("Замена слов в файле", task_10),
    "11": ("Парсинг табличных данных", task_11),
    "12": ("Сохранение структуры в бинарный файл", task_12),
    "13": ("Чтение бинарных данных", task_13),
    "14": ("Добавление записи в бинарный файл", task_14),
    "15": ("Произвольный доступ к записям", task_15),
    "16": ("Инверсия числовых данных", task_16),
    "17": ("Суммирование чисел из строки", task_17),
    "18": ("Разбор CSV-строки", task_18),
    "19": ("Формирование отчёта через ostringstream", task_19),
    "20": ("Валидация IP-адреса", task_20),
    "21": ("Мини-система учёта товаров", task_21),
}


def main():
    while True:
        print("\n" + "=" * 45)
        for number, (title, _) in TASKS.items():
            print(f"{number:>2}. {title}")
        print(" 0. Выход")
        print("=" * 45)

        line = read_line("Номер задачи -> ")
        if line is None:
            break  # ввод закрыт: просто завершаем программу
        choice = line.strip()
        if choice == "0":
            break
        if choice not in TASKS:
            print("Нет такой задачи")
            continue
        print()
        TASKS[choice][1]()


if __name__ == "__main__":
    main()
