import struct
import sys
from collections import namedtuple
from datetime import date, timedelta

LINE = "=" * 56
MAX_RECORDS = 20
TODAY = date.today()
DAY_SECONDS = 24 * 60 * 60
WEEKDAYS = ["понедельник", "вторник", "среда", "четверг", "пятница", "суббота", "воскресенье"]

# Описание поля записи. kind: text, int, real, date, time.
# size — байт под строку вместе с '\0', low/high — допустимый диапазон, digits — знаков после точки
Field = namedtuple("Field", "label kind size low high digits choices")

# Как поле лежит в структуре C++: код модуля struct, выравнивание и размер в байтах
C_TYPES = {"int": ("i", 4, 4), "real": ("d", 8, 8), "date": ("3i", 4, 12), "time": ("3i", 4, 12)}


def text_field(label, size, choices=None):
    return Field(label, "text", size, None, None, None, choices)


def int_field(label, low, high):
    return Field(label, "int", None, low, high, None, None)


def real_field(label, low, high, digits=2):
    return Field(label, "real", None, low, high, digits, None)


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


def read_time_interval():
    start = read_value(time_field("Начало интервала"))
    while True:
        end = read_value(time_field("Конец интервала"))
        if end >= start:
            return start, end
        print("Ошибка: конец интервала раньше начала")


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


def days_ago(count):
    return TODAY - timedelta(days=count)


def duration(start, end):
    """Секунды от start до end; если end меньше start, промежуток переходит через полночь."""
    return (end - start) % DAY_SECONDS


def minutes_text(seconds):
    return str(seconds // 60) if seconds % 60 == 0 else f"{seconds / 60:.2f}"


def end_time_text(start, seconds):
    total = start + seconds
    text = format_time(total % DAY_SECONDS)
    return text + " (след. день)" if total >= DAY_SECONDS else text


def weekday_text(day):
    return f"{day.isoweekday()} ({WEEKDAYS[day.weekday()]})"


def age_on(birth, day):
    """Полных лет на дату day."""
    return day.year - birth.year - ((day.month, day.day) < (birth.month, birth.day))


def end_after_start(start, end):
    return None if end > start else "окончание должно быть позже начала"


def not_in_future(day):
    return None if day <= TODAY else "дата не может быть позже сегодняшней"


# Вариант 1
RADIO = [text_field("Позывной", 32), real_field("Частота, МГц", 0, 100000, 3),
         date_field("Дата сеанса"), time_field("Начало"), time_field("Окончание"),
         int_field("Групп", 0, 10000000)]
RADIO_SAMPLE = [["RA3ABC", 145.5, date(2026, 12, 9), clock(10, 0, 0), clock(10, 30, 0), 450],
                ["UA9XYZ", 7.05, date(2026, 12, 9), clock(11, 15, 0), clock(11, 45, 30), 300],
                ["R2DE", 14.2, date(2026, 12, 9), clock(23, 50, 0), clock(0, 20, 0), 600],
                ["RA3ABC", 145.5, date(2026, 12, 10), clock(9, 0, 0), clock(9, 20, 0), 260],
                ["UB1KAA", 3.65, date(2026, 12, 9), clock(14, 0, 0), clock(14, 5, 0), 40]]


def radio_speed(record):
    *_, start, end, groups = record
    seconds = duration(start, end)
    speed = f"{groups * 60 / seconds:.2f}" if seconds else "—"
    return [format_time(seconds), speed]


def task_01():
    records = prepare(1, "Сеансы радиоэфира", RADIO, RADIO_SAMPLE)
    if records is None:
        return
    print("1) Скорость передачи групп в минуту по каждому сеансу")
    print_records(RADIO, records, ["Длительность", "Групп/мин"], radio_speed)
    print("\n2) Выход на связь в заданную дату и интервал времени")
    day = read_value(date_field("Дата"))
    start, end = read_time_interval()
    chosen = [record for record in records if record[2] == day and start <= record[3] <= end]
    print_found(RADIO, chosen, "В этот интервал на связь никто не выходил")


# Вариант 2
EMPLOYEES = [int_field("Таб. номер", 1, 999999), text_field("ФИО", 64),
             date_field("Дата рождения"), text_field("Пол", 8, ["м", "ж"]),
             date_field("Дата приёма"), text_field("Должность", 48),
             real_field("Оклад, руб.", 0, 10000000)]
EMPLOYEES_SAMPLE = [
    [101, "Иванов Иван Петрович", date(1962, 3, 15), "м", date(1988, 9, 1), "инженер", 85000.0],
    [102, "Петрова Анна Сергеевна", date(1968, 7, 20), "ж", date(1993, 2, 10), "бухгалтер", 72000.0],
    [103, "Сидоров Олег Ильич", date(1990, 11, 5), "м", date(2015, 6, 1), "программист", 120000.0],
    [104, "Кузнецова Мария Ивановна", date(1969, 1, 30), "ж", date(1999, 4, 12), "экономист",
     68000.0],
    [105, "Смирнов Павел Андреевич", date(1966, 12, 25), "м", date(1990, 3, 1), "мастер", 70000.0]]
PENSION_AGE = {"м": 60, "ж": 55}
LONG_SERVICE_YEARS = 30


def check_employee(record):
    _, _, birth, _, hired, *_ = record
    if birth < hired <= TODAY:
        return None
    return "дата приёма должна быть позже даты рождения и не позже сегодняшней"


def employee_age_and_days(record):
    _, _, birth, _, hired, *_ = record
    return [str(age_on(birth, TODAY)), str((TODAY - hired).days)]


def employee_age_and_service(record):
    _, _, birth, _, hired, *_ = record
    return [str(age_on(birth, TODAY)), str(age_on(hired, TODAY))]


def task_02():
    records = prepare(2, "Сотрудники предприятия", EMPLOYEES, EMPLOYEES_SAMPLE, check_employee)
    if records is None:
        return
    print(f"1) Возраст и отработанные дни на {format_date(TODAY)}")
    print_records(EMPLOYEES, records, ["Возраст", "Отработано дней"], employee_age_and_days)
    print(f"\n2) Пенсионеры (мужчины от 60, женщины от 55) со стажем от {LONG_SERVICE_YEARS} лет")
    chosen = [record for record in records
              if age_on(record[2], TODAY) >= PENSION_AGE[record[3]]
              and age_on(record[4], TODAY) >= LONG_SERVICE_YEARS]
    print_found(EMPLOYEES, chosen, "Таких сотрудников нет", ["Возраст", "Стаж, лет"],
                employee_age_and_service)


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


# Вариант 4
BUILDINGS = [text_field("Компания", 48), text_field("Объект", 64),
             int_field("Площадь, м2", 1, 10000000), date_field("Начало"),
             date_field("Окончание по плану"),
             text_field("Состояние", 24, ["строится", "сдан", "заморожен", "проект"])]
BUILDINGS_SAMPLE = [
    ["СтройИнвест", "ЖК «Северный», корпус 1", 12500, date(TODAY.year - 1, 3, 1),
     date(TODAY.year, 11, 30), "строится"],
    ["ГлавСтрой", "Школа на 800 мест", 9800, date(TODAY.year - 1, 6, 15),
     date(TODAY.year, 10, 1), "строится"],
    ["СтройИнвест", "Торговый центр «Речной»", 21000, date(TODAY.year - 2, 4, 1),
     date(TODAY.year, 12, 20), "сдан"],
    ["МегаДом", "Детский сад №5", 3200, date(TODAY.year, 2, 1), date(TODAY.year + 1, 3, 31),
     "строится"],
    ["ГлавСтрой", "Поликлиника", 5400, date(TODAY.year - 1, 9, 1), date(TODAY.year, 12, 31),
     "заморожен"]]


def check_building(record):
    if record[4] >= record[3]:
        return None
    return "плановое окончание раньше начала"


def task_04():
    records = prepare(4, "Городское строительство", BUILDINGS, BUILDINGS_SAMPLE, check_building)
    if records is None:
        return
    print("1) Объекты и плановая продолжительность строительства")
    print_records(BUILDINGS, records, ["Дней по плану"],
                  lambda record: [str((record[4] - record[3]).days)])
    print(f"\n2) Строящиеся объекты со сдачей в IV квартале {TODAY.year} года")
    chosen = [record for record in records if record[5] == "строится"
              and record[4].year == TODAY.year and record[4].month >= 10]
    if not chosen:
        print("Таких объектов нет")
    for number, record in enumerate(chosen, 1):
        print(f"  {number}. {record[1]} — до {format_date(record[4])}")


# Вариант 5
VISITS = [text_field("Страница", 64), text_field("IP-адрес", 32), text_field("Браузер", 32),
          date_field("Дата"), time_field("Время")]
VISITS_SAMPLE = [["/index.php", "192.168.1.10", "Chrome", days_ago(1), clock(9, 15, 20)],
                 ["/catalog.php", "10.0.0.5", "Firefox", days_ago(1), clock(10, 2, 0)],
                 ["/index.php", "172.16.0.3", "Edge", days_ago(1), clock(14, 30, 45)],
                 ["/index.php", "192.168.1.11", "Safari", days_ago(0), clock(9, 30, 0)],
                 ["/index.php", "10.0.0.7", "Yandex", days_ago(2), clock(11, 0, 0)],
                 ["/index.php", "10.0.0.8", "Chrome", days_ago(1), clock(21, 10, 5)]]
INDEX_PAGE = "index.php"


def task_05():
    records = prepare(5, "Счётчик посещений сайта", VISITS, VISITS_SAMPLE)
    if records is None:
        return
    print("1) Все посещения с днём недели (1 — понедельник)")
    print_records(VISITS, records, ["День недели"], lambda record: [weekday_text(record[3])])
    yesterday = days_ago(1)
    print(f"\n2) Посещения {INDEX_PAGE} вчера ({format_date(yesterday)}) в интервал времени")
    start, end = read_time_interval()
    chosen = [record for record in records if record[0].lower().endswith(INDEX_PAGE)
              and record[3] == yesterday and start <= record[4] <= end]
    print_found(VISITS, chosen, "Таких посещений нет")


# Вариант 6
PRODUCTS = [text_field("Товар", 48), text_field("Производитель", 48),
            date_field("Дата производства"), int_field("Срок годности, сут.", 1, 36500),
            real_field("Цена, руб.", 0, 10000000)]
PRODUCTS_SAMPLE = [
    ["Молоко", "Простоквашино", days_ago(5), 10, 89.9],
    ["Сыр", "Сыроварня", days_ago(40), 60, 650.0],
    ["Хлеб", "Хлебозавод №1", days_ago(1), 3, 45.5],
    ["Тушёнка", "Главпродукт", days_ago(400), 1095, 120.0],
    ["Йогурт", "Молочный двор", days_ago(12), 30, 55.0]]


def task_06():
    records = prepare(6, "Продуктовый магазин", PRODUCTS, PRODUCTS_SAMPLE)
    if records is None:
        return
    print("1) Продукты с датой окончания срока годности")
    print_records(PRODUCTS, records, ["Годен до"],
                  lambda record: [format_date(record[2] + timedelta(days=record[3]))])
    print(f"\n2) Товары, произведённые в указанном месяце {TODAY.year} года")
    month = read_value(int_field("Номер месяца", 1, 12))
    chosen = [record for record in records
              if record[2].year == TODAY.year and record[2].month == month]
    print_found(PRODUCTS, chosen, "Таких товаров нет")


# Вариант 7
EXAMS = [date_field("Дата"), text_field("Предмет", 64), text_field("Преподаватель", 64),
         text_field("Группа", 24), text_field("Аудитория", 24), time_field("Начало"),
         time_field("Окончание")]
EXAMS_SAMPLE = [
    [date(2026, 12, 21), "Математический анализ", "Иванов И. И.", "24.Б01", "305",
     clock(9, 0, 0), clock(12, 0, 0)],
    [date(2026, 12, 21), "Физика", "Петров П. П.", "24.Б02", "210", clock(13, 0, 0),
     clock(16, 0, 0)],
    [date(2026, 12, 21), "Программирование", "Сидорова А. В.", "24.Б03", "101",
     clock(10, 30, 0), clock(13, 30, 0)],
    [date(2026, 12, 24), "Алгебра", "Кузнецов К. К.", "24.Б01", "305", clock(9, 0, 0),
     clock(12, 0, 0)],
    [date(2026, 12, 26), "История", "Смирнова О. Н.", "24.Б02", "412", clock(11, 0, 0),
     clock(13, 0, 0)]]
NOON = clock(12, 0, 0)


def task_07():
    records = prepare(7, "Расписание сессии", EXAMS, EXAMS_SAMPLE,
                      lambda record: end_after_start(record[5], record[6]))
    if records is None:
        return
    print("1) Экзамены с днём недели (1 — понедельник)")
    print_records(EXAMS, records, ["День недели"], lambda record: [weekday_text(record[0])])
    print("\n2) Экзамены в первой половине дня (начало до 12:00)")
    day = read_value(date_field("Дата"))
    chosen = [record for record in records if record[0] == day and record[5] < NOON]
    print_found(EXAMS, chosen, "Таких экзаменов нет")


# Вариант 8
TRAINS = [text_field("№ поезда", 16), text_field("Отправление из", 48),
          time_field("Время отправления"), text_field("Прибытие в", 48),
          time_field("Время прибытия")]
TRAINS_SAMPLE = [["001К", "Киев", clock(21, 5, 0), "Львов", clock(6, 40, 0)],
                 ["092Л", "Киев", clock(7, 30, 0), "Одесса", clock(15, 10, 30)],
                 ["045Ш", "Харьков", clock(13, 0, 0), "Киев", clock(20, 45, 0)],
                 ["105Д", "Киев", clock(14, 20, 0), "Днепр", clock(22, 5, 0)],
                 ["063О", "Одесса", clock(23, 10, 0), "Киев", clock(7, 5, 0)]]
DEPARTURE_CITY = "киев"


def task_08():
    records = prepare(8, "Расписание поездов", TRAINS, TRAINS_SAMPLE)
    if records is None:
        return
    print("1) Поезда со временем в пути")
    print_records(TRAINS, records, ["В пути"],
                  lambda record: [format_time(duration(record[2], record[4]))])
    print("\n2) Поезда из Киева с отправлением в интервал времени")
    start, end = read_time_interval()
    chosen = [record for record in records
              if record[1].lower() == DEPARTURE_CITY and start <= record[2] <= end]
    print_found(TRAINS, chosen, "Таких поездов нет")


# Вариант 9
EVENTS = [text_field("Приложение", 48),
          text_field("Уровень", 32, ["ошибка", "предупреждение", "сведения"]),
          int_field("Код", 0, 65535), date_field("Дата"), time_field("Время")]
EVENTS_SAMPLE = [["Microsoft Office", "ошибка", 1000, days_ago(3), clock(10, 15, 30)],
                 ["Windows Update", "предупреждение", 20, days_ago(3), clock(11, 0, 0)],
                 ["Service Control Manager", "ошибка", 7031, days_ago(3), clock(23, 59, 59)],
                 ["Chrome", "сведения", 0, days_ago(1), clock(8, 0, 0)],
                 ["Defender", "ошибка", 1116, days_ago(10), clock(14, 22, 10)]]


def task_09():
    records = prepare(9, "Журнал событий Windows", EVENTS, EVENTS_SAMPLE,
                      lambda record: not_in_future(record[3]))
    if records is None:
        return
    print(f"1) События и сколько дней прошло на {format_date(TODAY)}")
    print_records(EVENTS, records, ["Прошло дней"],
                  lambda record: [str((TODAY - record[3]).days)])
    print("\n2) Ошибки за указанную дату")
    day = read_value(date_field("Дата"))
    chosen = [record for record in records if record[1] == "ошибка" and record[3] == day]
    print_found(EVENTS, chosen, "Ошибок за эту дату нет")


# Вариант 10
ATTENDANCE = [date_field("Дата"), text_field("ФИО", 64), text_field("Должность", 48),
              time_field("Приход"), time_field("Уход")]
ATTENDANCE_SAMPLE = [
    [date(2026, 12, 9), "Иванов И. И.", "инженер", clock(8, 55, 10), clock(18, 2, 0)],
    [date(2026, 12, 9), "Петрова А. С.", "бухгалтер", clock(12, 30, 0), clock(17, 0, 0)],
    [date(2026, 12, 9), "Сидоров О. И.", "программист", clock(10, 0, 0), clock(19, 30, 0)],
    [date(2026, 12, 10), "Кузнецова М. И.", "экономист", clock(13, 5, 0), clock(18, 0, 0)],
    [date(2026, 12, 9), "Смирнов П. А.", "мастер", clock(12, 0, 0), clock(20, 0, 0)]]


def task_10():
    records = prepare(10, "Учёт посещения работы", ATTENDANCE, ATTENDANCE_SAMPLE,
                      lambda record: end_after_start(record[3], record[4]))
    if records is None:
        return
    print("1) Записи с количеством часов на работе")
    print_records(ATTENDANCE, records, ["Часов"],
                  lambda record: [f"{(record[4] - record[3]) / 3600:.2f}"])
    print("\n2) Пришедшие во второй половине дня (после 12:00)")
    day = read_value(date_field("Дата"))
    chosen = [record for record in records if record[0] == day and record[3] > NOON]
    print_found(ATTENDANCE, chosen, "Таких сотрудников нет")


# Вариант 11
SHOWS = [text_field("Кинотеатр", 48), date_field("Дата"), text_field("Фильм", 64),
         text_field("Жанр", 32), time_field("Начало"), int_field("Длительность, мин", 1, 600)]
SHOWS_SAMPLE = [
    ["Аврора", date(2026, 12, 12), "Зимняя сказка", "драма", clock(19, 30, 0), 157],
    ["Аврора", date(2026, 12, 11), "Город огней", "комедия", clock(21, 0, 0), 110],
    ["Пик", date(2026, 12, 13), "Ночной экспресс", "триллер", clock(23, 10, 0), 125],
    ["Нева", date(2026, 12, 14), "Тихая гавань", "мелодрама", clock(18, 0, 0), 95],
    ["Нева", date(2026, 12, 13), "Последний рейс", "приключения", clock(11, 0, 0), 100]]


def task_11():
    records = prepare(11, "Афиша кинотеатра", SHOWS, SHOWS_SAMPLE)
    if records is None:
        return
    print("1) Время окончания каждого сеанса")
    print_records(SHOWS, records, ["Окончание"],
                  lambda record: [end_time_text(record[4], record[5] * 60)])
    print("\n2) Фильмы в выходные (суббота и воскресенье)")
    chosen = [record for record in records if record[1].isoweekday() >= 6]
    print_found(SHOWS, chosen, "В выходные сеансов нет", ["День недели"],
                lambda record: [weekday_text(record[1])])


# Вариант 12
MAILS = [text_field("Отправитель", 64), text_field("Получатель", 64), date_field("Дата"),
         time_field("Время"), int_field("Размер, Кб", 0, 10000000)]
MAILS_SAMPLE = [["ivanov@mail.ru", "petrov@yandex.ru", days_ago(2), clock(9, 15, 0), 120],
                ["sidorova@gmail.com", "ivanov@mail.ru", days_ago(2), clock(13, 40, 20), 2048],
                ["petrov@yandex.ru", "smirnov@mail.ru", days_ago(5), clock(10, 0, 0), 56],
                ["kuznetsov@inbox.ru", "sidorova@gmail.com", days_ago(2), clock(18, 5, 30), 15],
                ["ivanov@mail.ru", "kuznetsov@inbox.ru", days_ago(0), clock(8, 30, 0), 300]]


def task_12():
    records = prepare(12, "Статистика почтового сервера", MAILS, MAILS_SAMPLE,
                      lambda record: not_in_future(record[2]))
    if records is None:
        return
    print(f"1) Сообщения и сколько дней прошло с отправки на {format_date(TODAY)}")
    print_records(MAILS, records, ["Прошло дней"],
                  lambda record: [str((TODAY - record[2]).days)])
    print("\n2) Отправители в указанную дату и интервал времени")
    day = read_value(date_field("Дата"))
    start, end = read_time_interval()
    chosen = [record for record in records if record[2] == day and start <= record[3] <= end]
    print_found(MAILS, chosen, "В этот интервал сообщений не отправляли")


# Вариант 13
MAINTENANCE = [text_field("Канал", 48), date_field("Дата профилактики"), time_field("Начало"),
               time_field("Окончание")]
MAINTENANCE_SAMPLE = [["Первый городской", date(2026, 12, 15), clock(1, 0, 0), clock(5, 30, 0)],
                      ["Спорт-плюс", date(2026, 12, 16), clock(22, 30, 0), clock(2, 0, 0)],
                      ["Новости 24", date(2026, 12, 17), clock(10, 0, 0), clock(12, 15, 30)],
                      ["Кино ТВ", date(2026, 12, 18), clock(6, 0, 0), clock(8, 0, 0)],
                      ["Музыка", date(2026, 12, 19), clock(21, 59, 59), clock(23, 0, 0)]]
NIGHT_START = clock(22, 0, 0)
NIGHT_END = clock(6, 0, 0)


def task_13():
    records = prepare(13, "Профилактика на телестудии", MAINTENANCE, MAINTENANCE_SAMPLE)
    if records is None:
        return
    print("1) Каналы с длительностью профилактики в минутах")
    print_records(MAINTENANCE, records, ["Минут"],
                  lambda record: [minutes_text(duration(record[2], record[3]))])
    print("\n2) Профилактика с началом ночью (с 22:00 до 6:00)")
    chosen = [record for record in records if record[2] >= NIGHT_START or record[2] < NIGHT_END]
    print_found(MAINTENANCE, chosen, "Ночных профилактик нет")


# Вариант 14
STUDENTS = [int_field("№ п/п", 1, 1000), text_field("ФИО", 64),
            int_field("День рождения", 1, 31), int_field("Месяц рождения", 1, 12),
            int_field("Возраст", 1, 120)]


def student(number, name, birth):
    return [number, name, birth.day, birth.month, age_on(birth, TODAY)]


STUDENTS_SAMPLE = [student(1, "Алексеев Артём", date(2004, 2, 29)),
                   student(2, "Белова Дарья", date(2005, 6, 15)),
                   student(3, "Волков Никита", date(2006, 9, 1)),
                   student(4, "Громова Елена", date(2004, 12, 31)),
                   student(5, "Давыдов Илья", date(2008, 1, 10))]


def birth_year(record):
    """Год рождения по дню, месяцу и возрасту: если день рождения ещё не наступил, на год раньше."""
    _, _, day, month, age = record
    had_birthday = (month, day) <= (TODAY.month, TODAY.day)
    return TODAY.year - age - (0 if had_birthday else 1)


def check_student(record):
    if record[2] <= days_in_month(birth_year(record), record[3]):
        return None
    return "такой даты рождения при этом возрасте нет"


def birth_date(record):
    return date(birth_year(record), record[3], record[2])


def task_14():
    records = prepare(14, "Список группы студентов", STUDENTS, STUDENTS_SAMPLE, check_student)
    if records is None:
        return
    print("1) Полная дата рождения и день недели (1 — понедельник)")
    print_records(STUDENTS, records, ["Дата рождения", "День недели"],
                  lambda record: [format_date(birth_date(record)),
                                  weekday_text(birth_date(record))])
    print("\n2) Студенты, родившиеся в високосный год")
    chosen = [record for record in records if is_leap(birth_year(record))]
    print_found(STUDENTS, chosen, "Таких студентов нет", ["Дата рождения"],
                lambda record: [format_date(birth_date(record))])


# Вариант 15
DELIVERIES = [int_field("№ доставки", 1, 999999), text_field("Курьер", 64), date_field("Дата"),
              time_field("Выезд"), time_field("Вручение")]
DELIVERIES_SAMPLE = [[1001, "Орлов Сергей", date(2026, 12, 9), clock(9, 0, 0), clock(9, 45, 0)],
                     [1002, "Лебедева Ольга", date(2026, 12, 9), clock(12, 30, 0),
                      clock(14, 0, 0)],
                     [1003, "Орлов Сергей", date(2026, 12, 9), clock(11, 10, 0),
                      clock(13, 59, 59)],
                     [1004, "Зайцев Максим", date(2026, 12, 10), clock(8, 0, 0),
                      clock(8, 37, 30)],
                     [1005, "Лебедева Ольга", date(2026, 12, 9), clock(15, 0, 0),
                      clock(16, 20, 0)]]
DEADLINE = clock(14, 0, 0)


def task_15():
    records = prepare(15, "Курьерская служба", DELIVERIES, DELIVERIES_SAMPLE,
                      lambda record: end_after_start(record[3], record[4]))
    if records is None:
        return
    print("1) Доставки со временем выполнения в минутах")
    print_records(DELIVERIES, records, ["Минут"],
                  lambda record: [minutes_text(record[4] - record[3])])
    print("\n2) Доставки, завершённые до 14:00 указанной даты")
    day = read_value(date_field("Дата"))
    chosen = [record for record in records if record[2] == day and record[4] < DEADLINE]
    print_found(DELIVERIES, chosen, "Таких доставок нет")


# Вариант 16
RENTALS = [text_field("Код", 24), text_field("Модель", 48), date_field("Дата"),
           time_field("Начало"), time_field("Возврат")]
RENTALS_SAMPLE = [["S-101", "Электросамокат", date(2026, 12, 9), clock(9, 10, 0),
                   clock(9, 55, 30)],
                  ["B-205", "Городской велосипед", date(2026, 12, 9), clock(10, 0, 0),
                   clock(12, 30, 0)],
                  ["S-102", "Электросамокат", date(2026, 12, 9), clock(13, 20, 0),
                   clock(14, 5, 0)],
                  ["S-101", "Электросамокат", date(2026, 12, 10), clock(18, 45, 0),
                   clock(20, 0, 0)],
                  ["B-207", "Горный велосипед", date(2026, 12, 10), clock(23, 30, 0),
                   clock(1, 15, 0)]]
SCOOTER_MODEL = "электросамокат"


def ride_text(record):
    seconds = duration(record[3], record[4])
    return [f"{seconds // 3600} ч {seconds // 60 % 60:02} мин"]


def task_16():
    records = prepare(16, "Аренда велосипедов и самокатов", RENTALS, RENTALS_SAMPLE)
    if records is None:
        return
    print("1) Аренды с продолжительностью поездки")
    print_records(RENTALS, records, ["Поездка"], ride_text)
    print("\n2) Аренды модели «Электросамокат» с началом в интервал времени")
    start, end = read_time_interval()
    chosen = [record for record in records
              if record[1].lower() == SCOOTER_MODEL and start <= record[3] <= end]
    print_found(RENTALS, chosen, "Таких аренд нет")


# Вариант 17
MEETINGS = [text_field("Переговорная", 48), date_field("Дата"), time_field("Начало"),
            time_field("Окончание"), text_field("Ответственный", 64)]
MEETINGS_SAMPLE = [
    ["Байкал", date(2026, 12, 10), clock(15, 30, 0), clock(16, 45, 0), "Иванов И. И."],
    ["Ладога", date(2026, 12, 11), clock(10, 0, 0), clock(11, 0, 0), "Петрова А. С."],
    ["Байкал", date(2026, 12, 12), clock(16, 0, 0), clock(17, 0, 0), "Сидоров О. И."],
    ["Онега", date(2026, 12, 14), clock(15, 0, 0), clock(15, 40, 20), "Кузнецова М. И."],
    ["Ладога", date(2026, 12, 15), clock(17, 15, 0), clock(18, 0, 0), "Смирнов П. А."]]
AFTERNOON = clock(15, 0, 0)


def task_17():
    records = prepare(17, "Бронирование переговорных", MEETINGS, MEETINGS_SAMPLE,
                      lambda record: end_after_start(record[2], record[3]))
    if records is None:
        return
    print("1) Встречи с длительностью бронирования в минутах")
    print_records(MEETINGS, records, ["Минут"],
                  lambda record: [minutes_text(record[3] - record[2])])
    print("\n2) Встречи в рабочие дни (пн–пт) с началом после 15:00")
    chosen = [record for record in records
              if record[1].isoweekday() <= 5 and record[2] > AFTERNOON]
    print_found(MEETINGS, chosen, "Таких встреч нет", ["День недели"],
                lambda record: [weekday_text(record[1])])


# Вариант 18
TRIPS = [text_field("Госномер", 24), text_field("Водитель", 64), date_field("Отправление"),
         date_field("Прибытие"), real_field("Груз, т", 0, 100, 1)]
TRIPS_SAMPLE = [["А123ВС 78", "Орлов С. В.", date(2026, 12, 1), date(2026, 12, 3), 18.5],
                ["К456МН 47", "Зайцев М. А.", date(2026, 12, 1), date(2026, 12, 1), 6.0],
                ["Е789ОР 78", "Лебедев Д. И.", date(2026, 12, 1), date(2026, 12, 7), 10.0],
                ["Т321УХ 98", "Никитин П. П.", date(2026, 12, 2), date(2026, 12, 4), 12.3],
                ["В654СЕ 78", "Орлов С. В.", date(2026, 12, 1), date(2026, 12, 2), 10.5]]
HEAVY_LOAD = 10


def task_18():
    records = prepare(18, "Рейсы грузового транспорта", TRIPS, TRIPS_SAMPLE,
                      lambda record: None if record[3] >= record[2]
                      else "дата прибытия раньше даты отправления")
    if records is None:
        return
    print("1) Рейсы с длительностью в сутках")
    print_records(TRIPS, records, ["Суток"], lambda record: [str((record[3] - record[2]).days)])
    print(f"\n2) Рейсы в указанную дату с грузом больше {HEAVY_LOAD} т")
    day = read_value(date_field("Дата"))
    chosen = [record for record in records if record[2] == day and record[4] > HEAVY_LOAD]
    print_found(TRIPS, chosen, "Таких рейсов нет")


# Вариант 19
TRAININGS = [text_field("Секция", 48), text_field("Тренер", 64), date_field("Дата"),
             time_field("Начало"), int_field("Длительность, мин", 1, 600)]
TRAININGS_SAMPLE = [["Плавание", "Морозов А. А.", date(2026, 12, 14), clock(18, 0, 0), 60],
                    ["Бокс", "Соколов И. В.", date(2026, 12, 15), clock(19, 30, 0), 90],
                    ["Йога", "Волкова Е. С.", date(2026, 12, 16), clock(9, 0, 0), 75],
                    ["Футбол", "Ковалёв Д. Н.", date(2026, 12, 17), clock(21, 45, 0), 120],
                    ["Теннис", "Павлова М. О.", date(2026, 12, 18), clock(21, 30, 0), 60]]
EVENING_START = clock(18, 0, 0)
EVENING_END = clock(21, 30, 0)


def task_19():
    records = prepare(19, "Расписание спортивного клуба", TRAININGS, TRAININGS_SAMPLE)
    if records is None:
        return
    print("1) Занятия с днём недели и временем окончания")
    print_records(TRAININGS, records, ["День недели", "Окончание"],
                  lambda record: [weekday_text(record[2]),
                                  end_time_text(record[3], record[4] * 60)])
    print("\n2) Вечерние тренировки (начало с 18:00 до 21:30)")
    chosen = [record for record in records if EVENING_START <= record[3] <= EVENING_END]
    print_found(TRAININGS, chosen, "Вечерних тренировок нет")


# Вариант 20
CALLS = [text_field("Телефон", 32), text_field("Оператор", 64), date_field("Дата"),
         time_field("Начало"), int_field("Длительность, с", 0, DAY_SECONDS - 1)]
CALLS_SAMPLE = [["+79110000001", "Андреева Ю.", days_ago(1), clock(10, 0, 0), 185],
                ["+79210000002", "Белов К.", days_ago(1), clock(10, 20, 30), 600],
                ["+79310000003", "Андреева Ю.", days_ago(4), clock(23, 58, 0), 300],
                ["+79010000004", "Белов К.", days_ago(1), clock(15, 45, 0), 42],
                ["+79510000005", "Андреева Ю.", days_ago(0), clock(9, 5, 0), 1250]]


def task_20():
    records = prepare(20, "Звонки колл-центра", CALLS, CALLS_SAMPLE,
                      lambda record: not_in_future(record[2]))
    if records is None:
        return
    print(f"1) Звонки со временем окончания и давностью на {format_date(TODAY)}")
    print_records(CALLS, records, ["Окончание", "Прошло дней"],
                  lambda record: [end_time_text(record[3], record[4]),
                                  str((TODAY - record[2]).days)])
    print("\n2) Звонки в указанную дату и интервал времени")
    day = read_value(date_field("Дата"))
    start, end = read_time_interval()
    chosen = [record for record in records if record[2] == day and start <= record[3] <= end]
    print_found(CALLS, chosen, "В этот интервал звонков не было")


TASKS = {
    "1": ("Сеансы радиоэфира", task_01),
    "2": ("Сотрудники предприятия", task_02),
    "3": ("Биллинг интернет-провайдера", task_03),
    "4": ("Городское строительство", task_04),
    "5": ("Счётчик посещений сайта", task_05),
    "6": ("Продуктовый магазин", task_06),
    "7": ("Расписание сессии", task_07),
    "8": ("Расписание поездов", task_08),
    "9": ("Журнал событий Windows", task_09),
    "10": ("Учёт посещения работы", task_10),
    "11": ("Афиша кинотеатра", task_11),
    "12": ("Статистика почтового сервера", task_12),
    "13": ("Профилактика на телестудии", task_13),
    "14": ("Список группы студентов", task_14),
    "15": ("Курьерская служба", task_15),
    "16": ("Аренда велосипедов и самокатов", task_16),
    "17": ("Бронирование переговорных", task_17),
    "18": ("Рейсы грузового транспорта", task_18),
    "19": ("Расписание спортивного клуба", task_19),
    "20": ("Звонки колл-центра", task_20),
}


def main():
    while True:
        print("\n" + "=" * 50)
        for number, (title, _) in TASKS.items():
            print(f"{number:>2}. {title}")
        print(" 0. Выход")
        print("=" * 50)

        choice = read_text("Номер варианта -> ")
        if choice == "0":
            break

        print()
        if choice in TASKS:
            TASKS[choice][1]()
        else:
            print("Нет такого варианта")


if __name__ == "__main__":
    main()
