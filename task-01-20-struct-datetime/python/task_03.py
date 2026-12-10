import struct
import sys
from collections import namedtuple
from datetime import date

LINE = "=" * 56
MAX_RECORDS = 20
DAY_SECONDS = 24 * 60 * 60


# Описание поля записи. kind: text, int, real, date, time.
# size — байт под строку вместе с '\0', low/high — допустимый диапазон, digits — знаков после точки
Field = namedtuple("Field", "label kind size low high digits choices")


# Как поле лежит в структуре C++: код модуля struct, выравнивание и размер в байтах
C_TYPES = {"int": ("i", 4, 4), "real": ("d", 8, 8), "date": ("3i", 4, 12), "time": ("3i", 4, 12)}


def text_field(label, size, choices=None):
    return Field(label, "text", size, None, None, None, choices)


def int_field(label, low, high):
    return Field(label, "int", None, low, high, None, None)


def date_field(label):
    return Field(label, "date", None, 1900, 2100, None, None)


def time_field(label):
    return Field(label, "time", None, None, None, None, None)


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


def is_leap(year):
    return (year % 4 == 0 and year % 100 != 0) or year % 400 == 0


def days_in_month(year, month):
    days = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
    return 29 if month == 2 and is_leap(year) else days[month - 1]


def parse_date(text):
    """Дата ДД.ММ.ГГГГ или ДДММГГГГ; None, если такой даты нет."""
    if len(text) == 8 and is_number(text):
        text = f"{text[:2]}.{text[2:4]}.{text[4:]}"
    parts = parse_parts(text, ".", 3)
    if parts is None:
        return None
    day, month, year = parts
    if not 1900 <= year <= 2100 or not 1 <= month <= 12:
        return None
    if not 1 <= day <= days_in_month(year, month):
        return None
    return date(year, month, day)


def parse_time(text):
    """Секунды от начала суток для ЧЧ:ММ:СС; None, если время неверное."""
    parts = parse_parts(text, ":", 3)
    if parts is None or parts[0] > 23 or parts[1] > 59 or parts[2] > 59:
        return None
    return clock(*parts)


def clock(hours, minutes, seconds):
    return hours * 3600 + minutes * 60 + seconds


def read_int(prompt, low, high):
    while True:
        text = read_text(prompt)
        if is_number(text) and low <= int(text) <= high:
            return int(text)
        print(f"Ошибка: нужно целое число от {low} до {high}")


def field_prompt(field):
    hint = ""
    if field.choices:
        hint = f" ({'/'.join(field.choices)})"
    elif field.kind == "date":
        hint = " (ДД.ММ.ГГГГ)"
    elif field.kind == "time":
        hint = " (ЧЧ:ММ:СС)"
    return f"  {field.label}{hint}: "


def read_value(field):
    """Запрашивает значение поля, пока не введут верно."""
    prompt = field_prompt(field)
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
            value = parse_date(text)
            if value is not None:
                return value
            print("Ошибка: нужна дата ДД.ММ.ГГГГ или ДДММГГГГ, год от 1900 до 2100")
        else:
            value = parse_time(text)
            if value is not None:
                return value
            print("Ошибка: нужно время в виде ЧЧ:ММ:СС")


def read_date_interval():
    first = read_value(date_field("Начальная дата"))
    while True:
        last = read_value(date_field("Конечная дата"))
        if last >= first:
            return first, last
        print("Ошибка: конечная дата раньше начальной")


def pack(fields, record):
    values = []
    for field, value in zip(fields, record):
        if field.kind == "text":
            values.append(value.encode("utf-8"))  # pack дополняет строку нулями
        elif field.kind == "date":
            values += [value.day, value.month, value.year]
        elif field.kind == "time":
            values += [value // 3600, value // 60 % 60, value % 60]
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
            record.append(clock(next(values), next(values), next(values)))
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


def format_time(seconds):
    return f"{seconds // 3600:02}:{seconds // 60 % 60:02}:{seconds % 60:02}"


def format_value(field, value):
    if field.kind == "real":
        return f"{value:.{field.digits}f}"
    if field.kind == "date":
        return format_date(value)
    if field.kind == "time":
        return format_time(value)
    return str(value)


def print_rows(headers, rows):
    """Таблица с номерами строк; ширина столбцов подбирается по содержимому."""
    headers = ["№"] + headers
    rows = [[str(number)] + row for number, row in enumerate(rows, 1)]
    widths = [max(len(row[column]) for row in [headers] + rows) for column in range(len(headers))]
    print("  ".join(cell.ljust(width) for cell, width in zip(headers, widths)).rstrip())
    print("-" * (sum(widths) + 2 * (len(widths) - 1)))
    for row in rows:
        print("  ".join(cell.ljust(width) for cell, width in zip(row, widths)).rstrip())


def print_records(fields, records, extra_headers=(), extra=None):
    """Записи таблицей; extra(record) добавляет к строке вычисленные столбцы."""
    rows = []
    for record in records:
        row = [format_value(field, value) for field, value in zip(fields, record)]
        rows.append(row + (extra(record) if extra else []))
    print_rows([field.label for field in fields] + list(extra_headers), rows)


def print_found(fields, records, empty_message, extra_headers=(), extra=None):
    if records:
        print_records(fields, records, extra_headers, extra)
    else:
        print(empty_message)


def prepare(variant, title, fields, sample, check=None):
    """Создаёт бинарный файл варианта (пример или ввод с клавиатуры) и читает записи из него.

    check(record) возвращает текст ошибки, если поля записи не согласуются друг с другом.
    """
    print_title(f"Вариант {variant}. {title}")
    count = read_int("Сколько записей ввести (0 — записать пример): ", 0, MAX_RECORDS)
    records = sample
    if count > 0:
        records = []
        while len(records) < count:
            print(f"Запись {len(records) + 1}")
            record = [read_value(field) for field in fields]
            error = check(record) if check else None
            if error:
                print(f"Ошибка: {error}. Введите запись заново")
            else:
                records.append(record)

    file_name = f"variant_{variant:02}.dat"
    if not write_records(file_name, fields, records):
        return None
    size = record_format(fields).size
    print(f"\nЗаписано в {file_name}: {len(records)} (по {size} байт)")
    records = read_records(file_name, fields)
    if records is None:
        return None
    print(f"Прочитано из файла: {len(records)}\n")
    return records


def duration(start, end):
    """Секунды от start до end; если end меньше start, промежуток переходит через полночь."""
    return (end - start) % DAY_SECONDS


# Вариант 3
BILLING = [text_field("Логин", 32), date_field("Дата"), time_field("Начало"),
           time_field("Конец"), int_field("Принято, Кб", 0, 100000000),
           int_field("Отправлено, Кб", 0, 100000000)]
BILLING_SAMPLE = [
    ["ivanov", date(2026, 12, 1), clock(8, 15, 0), clock(9, 40, 30), 15360, 2048],
    ["petrova", date(2026, 12, 2), clock(22, 30, 0), clock(1, 10, 0), 40960, 5120],
    ["ivanov", date(2026, 12, 5), clock(12, 0, 0), clock(12, 20, 0), 10240, 1024],
    ["sidorov", date(2026, 12, 7), clock(19, 5, 10), clock(21, 0, 0), 25600, 512],
    ["kuznetsov", date(2026, 11, 28), clock(10, 0, 0), clock(11, 0, 0), 51200, 1000]]
TRAFFIC_LIMIT_MB = 20


def traffic_mb(record):
    return (record[4] + record[5]) / 1024


def session_cells(record):
    return [format_time(duration(record[2], record[3])), f"{traffic_mb(record):.2f}"]


def task_03():
    records = prepare(3, "Биллинг интернет-провайдера", BILLING, BILLING_SAMPLE)
    if records is None:
        return
    print("1) Длительность и трафик каждого сеанса")
    print_records(BILLING, records, ["Длительность", "Трафик, Мб"], session_cells)
    print(f"\n2) Сеансы с трафиком больше {TRAFFIC_LIMIT_MB} Мб за период")
    first, last = read_date_interval()
    chosen = [record for record in records
              if first <= record[1] <= last and traffic_mb(record) > TRAFFIC_LIMIT_MB]
    print_found(BILLING, chosen, "Таких сеансов нет", ["Трафик, Мб"],
                lambda record: [f"{traffic_mb(record):.2f}"])


if __name__ == "__main__":
    task_03()
