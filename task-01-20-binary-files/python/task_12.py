import struct
import sys
from collections import namedtuple
from datetime import date

LINE = "=" * 56
MAX_RECORDS = 20
# Описание поля записи. kind: text, int, real, date, time.
# size — байт под строку вместе с '\0', low/high — допустимый диапазон, digits — знаков после точки
Field = namedtuple("Field", "label kind size low high digits choices")
# Как поле лежит в структуре C++: код модуля struct, выравнивание и размер в байтах
C_TYPES = {"int": ("i", 4, 4), "real": ("d", 8, 8), "date": ("3i", 4, 12), "time": ("2i", 4, 8)}


def text_field(label, size, choices=None):
    return Field(label, "text", size, None, None, None, choices)


def real_field(label, low, high, digits=2):
    return Field(label, "real", None, low, high, digits, None)


def date_field(label):
    return Field(label, "date", None, 1900, 2100, None, None)


def record_format(fields):
    """Формат записи с теми же байтами выравнивания, что у структуры C++."""
    layout, offset, max_align = "<", 0, 1
    for field in fields:
        if field.kind == "text":
            code, align, size = f"{field.size}s", 1, field.size
        else:
            code, align, size = C_TYPES[field.kind]
        padding = -offset % align
        layout += f"{padding}x{code}" if padding else code
        offset += padding + size
        max_align = max(max_align, align)
    tail = -offset % max_align
    return struct.Struct(layout + (f"{tail}x" if tail else ""))


def print_title(title):
    print(LINE)
    print(title)
    print(LINE)


def read_text(prompt):
    """Читает строку без пробелов по краям; если ввод закрыт, завершает программу."""
    try:
        return input(prompt).strip(" \t\r\n")
    except EOFError:
        print()
        sys.exit(0)


def is_number(text):
    return 0 < len(text) <= 9 and all("0" <= char <= "9" for char in text)


def parse_parts(text, separator, count):
    """Делит строку на count целых неотрицательных чисел; None, если не получилось."""
    parts = text.split(separator)
    if len(parts) != count or not all(is_number(part) for part in parts):
        return None
    return [int(part) for part in parts]


def parse_real(text):
    """Число вида 12, 12.5 или 12,5; None, если это не число."""
    parts = text.replace(",", ".").split(".")
    if len(parts) > 2 or not all(is_number(part) for part in parts):
        return None
    return float(".".join(parts))


def days_in_month(year, month):
    days = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
    leap = (year % 4 == 0 and year % 100 != 0) or year % 400 == 0
    return 29 if month == 2 and leap else days[month - 1]


def parse_date(text, min_year, max_year):
    parts = parse_parts(text, ".", 3)
    if parts is None:
        return None
    day, month, year = parts
    if not min_year <= year <= max_year or not 1 <= month <= 12:
        return None
    if not 1 <= day <= days_in_month(year, month):
        return None
    return date(year, month, day)


def parse_time(text):
    """Минуты от начала суток для ЧЧ:ММ; None, если время неверное."""
    parts = parse_parts(text, ":", 2)
    if parts is None or parts[0] > 23 or parts[1] > 59:
        return None
    return parts[0] * 60 + parts[1]


def read_int(prompt, low, high):
    while True:
        text = read_text(prompt)
        if is_number(text) and low <= int(text) <= high:
            return int(text)
        print(f"Ошибка: нужно целое число от {low} до {high}")


def read_value(field):
    """Запрашивает значение поля, пока не введут верно."""
    prompt = f"  {field.label}"
    if field.choices:
        prompt += f" ({'/'.join(field.choices)})"
    prompt += ": "
    while True:
        text = read_text(prompt)
        if field.kind == "text":
            max_chars = (field.size - 1) // 2  # русская буква занимает 2 байта
            if field.choices:
                if text.lower() in field.choices:
                    return text.lower()
                print(f"Ошибка: нужно одно из значений: {', '.join(field.choices)}")
                continue
            if 0 < len(text) <= max_chars and len(text.encode("utf-8")) < field.size:
                return text
            print(f"Ошибка: нужно от 1 до {max_chars} символов")
        elif field.kind == "int":
            if is_number(text) and field.low <= int(text) <= field.high:
                return int(text)
            print(f"Ошибка: нужно целое число от {field.low} до {field.high}")
        elif field.kind == "real":
            value = parse_real(text)
            if value is not None and field.low <= value <= field.high:
                return value
            print(f"Ошибка: нужно число от {field.low} до {field.high}")
        elif field.kind == "date":
            value = parse_date(text, field.low, field.high)
            if value is not None:
                return value
            print(f"Ошибка: нужна дата в виде ДД.ММ.ГГГГ, год от {field.low} до {field.high}")
        else:
            value = parse_time(text)
            if value is not None:
                return value
            print("Ошибка: нужно время в виде ЧЧ:ММ")


def pack(fields, record):
    values = []
    for field, value in zip(fields, record):
        if field.kind == "text":
            values.append(value.encode("utf-8"))  # pack дополняет строку нулями
        elif field.kind == "date":
            values += [value.day, value.month, value.year]
        elif field.kind == "time":
            values += [value // 60, value % 60]
        else:
            values.append(value)
    return record_format(fields).pack(*values)


def unpack(fields, data):
    values = iter(record_format(fields).unpack(data))
    record = []
    for field in fields:
        if field.kind == "text":
            record.append(next(values).split(b"\0")[0].decode("utf-8"))
        elif field.kind == "date":
            day, month, year = next(values), next(values), next(values)
            record.append(date(year, month, day))
        elif field.kind == "time":
            hours, minutes = next(values), next(values)
            record.append(hours * 60 + minutes)
        else:
            record.append(next(values))
    return record


def write_records(file_name, fields, records):
    try:
        with open(file_name, "wb") as file:  # "b" — байты без преобразований
            file.write(b"".join(pack(fields, record) for record in records))
    except OSError:
        print(f"Не удалось создать файл {file_name}")
        return False
    return True


def read_records(file_name, fields):
    size = record_format(fields).size
    try:
        with open(file_name, "rb") as file:
            data = file.read()
    except OSError:
        print(f"Не удалось открыть файл {file_name}")
        return None
    return [unpack(fields, data[start:start + size])
            for start in range(0, len(data) - size + 1, size)]


def format_date(value):
    return f"{value.day:02}.{value.month:02}.{value.year:04}"


def format_value(field, value):
    if field.kind == "real":
        return f"{value:.{field.digits}f}"
    if field.kind == "date":
        return format_date(value)
    if field.kind == "time":
        return f"{value // 60:02}:{value % 60:02}"
    return str(value)


def print_table(fields, records):
    headers = ["№"] + [field.label for field in fields]
    rows = [[str(number)] + [format_value(field, value) for field, value in zip(fields, record)]
            for number, record in enumerate(records, 1)]
    widths = [max(len(row[column]) for row in [headers] + rows) for column in range(len(headers))]
    print("  ".join(cell.ljust(width) for cell, width in zip(headers, widths)).rstrip())
    print("-" * (sum(widths) + 2 * (len(widths) - 1)))
    for row in rows:
        print("  ".join(cell.ljust(width) for cell, width in zip(row, widths)).rstrip())


def prepare(variant, title, fields, sample):
    """Создаёт бинарный файл варианта (пример или ввод с клавиатуры) и читает записи из него."""
    print_title(f"Вариант {variant}. {title}")
    count = read_int("Сколько записей ввести (0 — записать пример): ", 0, MAX_RECORDS)
    records = sample
    if count > 0:
        records = []
        for number in range(1, count + 1):
            print(f"Запись {number}")
            records.append([read_value(field) for field in fields])

    file_name = f"variant_{variant:02}.dat"
    if not write_records(file_name, fields, records):
        return None
    size = record_format(fields).size
    print(f"\nЗаписано в {file_name}: {len(records)} (по {size} байт)")
    records = read_records(file_name, fields)
    if records is None:
        return None
    print(f"Прочитано из файла: {len(records)}\n")
    print_table(fields, records)
    print()
    return records


def age_on(birth, day):
    """Полных лет на дату day."""
    return day.year - birth.year - ((day.month, day.day) < (birth.month, birth.day))


# Вариант 12
EMPLOYEES = [text_field("Фамилия", 32), text_field("Должность", 32),
             real_field("Зарплата, руб.", 0, 10000000), date_field("Дата рождения")]
EMPLOYEES_SAMPLE = [["Иванов", "менеджер", 80000.0, date(1998, 5, 15)],
                    ["Петров", "программист", 150000.0, date(2000, 10, 10)],
                    ["Сидоров", "аналитик", 120000.0, date(1990, 1, 1)],
                    ["Козлова", "дизайнер", 95000.0, date(1999, 12, 20)],
                    ["Морозов", "стажёр", 40000.0, date(2004, 9, 1)],
                    ["Белова", "тестировщик", 110000.0, date(2001, 3, 3)]]


def task_12():
    records = prepare(12, "Молодые сотрудники с зарплатой выше средней", EMPLOYEES,
                      EMPLOYEES_SAMPLE)
    if records is None:
        return
    average = sum(record[2] for record in records) / len(records)
    today = date.today()
    chosen = [record for record in records
              if record[2] > average and age_on(record[3], today) < 30]
    print(f"Средняя зарплата: {average:.2f} руб.")
    print("Сотрудники моложе 30 лет с зарплатой выше средней:")
    if chosen:
        print_table(EMPLOYEES, chosen)
    else:
        print("  таких сотрудников нет")


if __name__ == "__main__":
    task_12()
