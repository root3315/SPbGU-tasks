import struct
import sys
from collections import namedtuple
from datetime import date

LINE = "=" * 56
MAX_RECORDS = 20
THIS_YEAR = date.today().year

# Описание поля записи. kind: text, int, real, date, time.
# size — байт под строку вместе с '\0', low/high — допустимый диапазон, digits — знаков после точки
Field = namedtuple("Field", "label kind size low high digits choices")

# Как поле лежит в структуре C++: код модуля struct, выравнивание и размер в байтах
C_TYPES = {"int": ("i", 4, 4), "real": ("d", 8, 8), "date": ("3i", 4, 12), "time": ("2i", 4, 8)}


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


def print_card(fields, record):
    for field, value in zip(fields, record):
        print(f"  {field.label}: {format_value(field, value)}")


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


def contains_words(text, *words):
    """Есть ли в тексте все слова (без учёта регистра)."""
    parts = text.lower().split()
    return all(word in parts for word in words)


def age_on(birth, day):
    """Полных лет на дату day."""
    return day.year - birth.year - ((day.month, day.day) < (birth.month, birth.day))


# Вариант 1
GOODS = [text_field("Наименование", 48), real_field("Цена, руб.", 0, 10000000),
         int_field("Количество", 0, 1000000)]
GOODS_SAMPLE = [["Хлеб", 45.5, 120], ["Молоко", 89.9, 80], ["Сыр", 650.0, 15],
                ["Яблоки", 129.99, 40], ["Чай", 210.0, 0]]


def task_01():
    records = prepare(1, "Стоимость товаров", GOODS, GOODS_SAMPLE)
    if records is None:
        return
    total = sum(price * count for _, price, count in records)
    quantity = sum(count for *_, count in records)
    print(f"Общая стоимость товара: {total:.2f} руб.")
    print(f"Средняя цена по позициям: {sum(price for _, price, _ in records) / len(records):.2f} руб.")
    if quantity > 0:
        print(f"Средняя цена единицы товара: {total / quantity:.2f} руб.")
    else:
        print("Товара в наличии нет")


# Вариант 2
STOCK = [text_field("Наименование", 48), real_field("Цена, руб.", 0, 10000000),
         text_field("Ед. изм.", 24)]
STOCK_SAMPLE = [["Цемент", 520.0, "мешок"], ["Кирпич", 18.5, "шт"], ["Краска", 1450.0, "банка"],
                ["Ламинат", 1450.0, "упаковка"], ["Гвозди", 320.0, "кг"]]


def task_02():
    records = prepare(2, "Самый дорогой товар", STOCK, STOCK_SAMPLE)
    if records is None:
        return
    top = max(price for _, price, _ in records)
    print("Самый дорогой товар на складе:")
    print_table(STOCK, [record for record in records if record[1] == top])


# Вариант 3
WORKERS = [text_field("Работник", 48), text_field("Должность", 48),
           real_field("Зарплата, руб.", 0, 10000000)]
WORKERS_SAMPLE = [["Иванов И. И.", "слесарь", 65000.0], ["Петров П. П.", "токарь", 70000.0],
                  ["Сидоров С. С.", "Слесарь-ремонтник", 72000.0],
                  ["Кузнецов К. К.", "инженер", 90000.0], ["Смирнов А. А.", "слесарь", 58000.0]]


def task_03():
    records = prepare(3, "Зарплата слесарей", WORKERS, WORKERS_SAMPLE)
    if records is None:
        return
    salaries = [salary for _, position, salary in records if "слесарь" in position.lower()]
    if not salaries:
        print("Слесарей на заводе нет")
        return
    print(f"Слесарей: {len(salaries)}")
    print(f"Средняя зарплата слесарей: {sum(salaries) / len(salaries):.2f} руб.")


# Варианты 4 и 5
SCREENS = [text_field("Фирма", 32), real_field("Диагональ, дюйм", 1, 200, 1),
           real_field("Цена, руб.", 0, 10000000)]
MONITORS_SAMPLE = [["LG", 24.0, 15990.0], ["Samsung", 18.5, 9990.0], ["Dell", 27.0, 28990.0],
                   ["AOC", 19.0, 11490.0], ["Acer", 21.5, 12990.0]]
TV_SAMPLE = [["Samsung", 43.0, 35990.0], ["Samsung", 32.0, 21990.0], ["LG", 50.0, 45990.0],
             ["SAMSUNG", 55.0, 59990.0], ["Xiaomi", 43.0, 27990.0], ["samsung", 65.0, 89990.0]]


def task_04():
    records = prepare(4, "Мониторы от 19 дюймов", SCREENS, MONITORS_SAMPLE)
    if records is None:
        return
    large = [record for record in records if record[1] >= 19]
    if not large:
        print("Мониторов от 19 дюймов нет")
        return
    print("Мониторы от 19 дюймов:")
    print_table(SCREENS, large)
    print(f"\nСредняя цена: {sum(price for *_, price in large) / len(large):.2f} руб.")


def task_05():
    records = prepare(5, "Телевизоры Samsung больше 32 дюймов", SCREENS, TV_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records if record[0].lower() == "samsung" and record[1] > 32]
    print(f"Телевизоров Samsung больше 32 дюймов: {len(chosen)}")
    if chosen:
        print_table(SCREENS, chosen)


# Вариант 6
COMPUTERS_FULL = [text_field("Компьютер", 40), real_field("Процессор, ГГц", 0, 10, 1),
                  int_field("ОЗУ, ГБ", 1, 4096), int_field("Диск, ГБ", 1, 100000),
                  text_field("Тип монитора", 24), real_field("Монитор, дюйм", 1, 100, 1),
                  real_field("Цена, руб.", 0, 10000000)]
COMPUTERS_FULL_SAMPLE = [["HP Pavilion", 3.6, 8, 512, "IPS", 23.8, 64990.0],
                         ["Lenovo IdeaCentre", 3.9, 16, 1000, "VA", 27.0, 89990.0],
                         ["Acer Aspire", 4.5, 4, 500, "TN", 21.5, 45990.0],
                         ["Old Office", 4.8, 1, 250, "TN", 19.0, 15000.0]]


def task_06():
    records = prepare(6, "Самый производительный компьютер", COMPUTERS_FULL,
                      COMPUTERS_FULL_SAMPLE)
    if records is None:
        return
    suitable = [record for record in records if record[2] >= 2]
    if not suitable:
        print("Компьютеров с ОЗУ от 2 ГБ нет")
        return
    best = max(suitable, key=lambda record: record[1])  # при равенстве — первый в файле
    print("Компьютер с наибольшей частотой процессора при ОЗУ от 2 ГБ:")
    print_card(COMPUTERS_FULL, best)


# Вариант 7
COMPUTERS = [text_field("Компьютер", 40), real_field("Процессор, ГГц", 0, 10, 1),
             int_field("ОЗУ, ГБ", 1, 4096), int_field("Диск, ГБ", 1, 100000),
             real_field("Цена, руб.", 0, 10000000)]
COMPUTERS_SAMPLE = [["Asus ROG", 3.8, 16, 1000, 129990.0], ["Asus VivoPC", 2.0, 4, 256, 29990.0],
                    ["HP Pavilion", 3.6, 8, 512, 64990.0],
                    ["ASUS ExpertCenter", 2.9, 8, 512, 54990.0], ["Lenovo", 2.4, 8, 256, 39990.0]]


def task_07():
    records = prepare(7, "Компьютеры Asus быстрее 2 ГГц", COMPUTERS, COMPUTERS_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if contains_words(record[0], "asus") and record[1] > 2]
    if not chosen:
        print("Компьютеров Asus с частотой больше 2 ГГц нет")
        return
    print("Компьютеры Asus с частотой больше 2 ГГц:")
    print_table(COMPUTERS, chosen)
    print(f"\nОбщая стоимость: {sum(record[4] for record in chosen):.2f} руб.")


# Вариант 8
PLAYERS = [text_field("Фамилия", 32),
           text_field("Амплуа", 32, ["вратарь", "защитник", "полузащитник", "нападающий"]),
           int_field("Возраст", 14, 60), int_field("Игр в сезоне", 0, 200),
           date_field("Дата игры"), int_field("Голов", 0, 50)]
PLAYERS_SAMPLE = [
    ["Смирнов", "нападающий", 27, 18, date(2026, 3, 1), 3],
    ["Смирнов", "нападающий", 27, 18, date(2026, 3, 8), 1],
    ["Смирнов", "нападающий", 27, 18, date(2026, 3, 15), 0],
    ["Смирнов", "нападающий", 27, 18, date(2026, 3, 22), 1],
    ["Смирнов", "нападающий", 27, 18, date(2026, 3, 29), 1],
    ["Смирнов", "нападающий", 27, 18, date(2026, 4, 5), 0],
    ["Козлов", "нападающий", 24, 15, date(2026, 3, 1), 0],
    ["Козлов", "нападающий", 24, 15, date(2026, 3, 8), 1],
    ["Козлов", "нападающий", 24, 15, date(2026, 3, 22), 2],
    ["Козлов", "нападающий", 24, 15, date(2026, 4, 5), 1],
    ["Попов", "полузащитник", 29, 20, date(2026, 3, 15), 3],
]


def task_08():
    records = prepare(8, "Лучший нападающий", PLAYERS, PLAYERS_SAMPLE)
    if records is None:
        return
    forwards = [record for record in records if record[1] == "нападающий"]
    if not forwards:
        print("Нападающих в файле нет")
        return
    last_games = sorted({record[4] for record in records})[-5:]
    print("Последние игры клуба: " + ", ".join(format_date(day) for day in last_games))
    goals = {}
    for surname, _, _, _, day, scored in forwards:
        goals[surname] = goals.get(surname, 0) + (scored if day in last_games else 0)
    print("Голы нападающих за эти игры:")
    for surname, scored in goals.items():
        print(f"  {surname}: {scored}")
    best = max(goals.values())
    leaders = [surname for surname, scored in goals.items() if scored == best]
    print(f"Лучший нападающий: {', '.join(leaders)} (голов: {best})")


# Вариант 9
BOOKS = [text_field("Автор", 40), text_field("Название", 64), int_field("Тираж", 1, 100000000),
         real_field("Цена, руб.", 0, 1000000), int_field("Год издания", 1450, 2100)]
BOOKS_SAMPLE = [["Агата Кристи", "Убийство в Восточном экспрессе", 50000, 450.0, 2019],
                ["Борис Акунин", "Азазель", 100000, 390.0, 2018],
                ["Агата Кристи", "Убийство Роджера Экройда", 30000, 420.0, 2020],
                ["Дарья Донцова", "Крутые наследнички", 80000, 250.0, 2021],
                ["Иван Петров", "Тихое убийство", 5000, 300.0, 2023]]


def task_09():
    records = prepare(9, "Книги со словом «Убийство»", BOOKS, BOOKS_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records if "убийство" in record[1].lower()]
    if not chosen:
        print("Книг со словом «Убийство» в названии нет")
        return
    authors = []
    for record in chosen:
        if record[0] not in authors:
            authors.append(record[0])
    print("Авторы, у которых в названии есть «Убийство»: " + ", ".join(authors))
    print_table(BOOKS, chosen)


# Вариант 10
EDUCATION = ["высшее", "среднее специальное", "среднее"]
SEXES = ["м", "ж"]
WOMEN_PENSION_AGE = 60
STAFF = [text_field("Фамилия", 32), int_field("Возраст", 14, 100),
         text_field("Образование", 40, EDUCATION), text_field("Должность", 32),
         text_field("Пол", 4, SEXES)]
STAFF_SAMPLE = [["Иванова", 59, "среднее", "бухгалтер", "ж"],
                ["Петрова", 59, "высшее", "экономист", "ж"],
                ["Сидорова", 45, "среднее специальное", "кассир", "ж"],
                ["Кузнецов", 59, "среднее", "водитель", "м"],
                ["Орлова", 59, "среднее специальное", "повар", "ж"]]


def task_10():
    records = prepare(10, "Пенсия в этом году", STAFF, STAFF_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if record[4] == "ж" and record[2] != "высшее" and record[1] == WOMEN_PENSION_AGE - 1]
    print(f"Женщины без высшего образования, которым в этом году исполнится "
          f"{WOMEN_PENSION_AGE} лет:")
    if chosen:
        print_table(STAFF, chosen)
    else:
        print("  таких работников нет")


# Вариант 11
ALBUMS = [text_field("Исполнитель", 40), text_field("Альбом", 48), int_field("Тираж", 1, 100000000),
          int_field("Год выпуска", 1900, 2100), real_field("Цена, руб.", 0, 1000000)]
ALBUMS_SAMPLE = [["Квартет Бриз", "Летний свинг", 1500, THIS_YEAR, 650.0],
                 ["Анна Рэй", "Полночь", 800, THIS_YEAR, 700.0],
                 ["Джаз-бэнд Город", "Огни", 3000, THIS_YEAR - 1, 500.0],
                 ["Трио Север", "Холодный блюз", 2000, THIS_YEAR, 45.0],
                 ["Квартет Бриз", "Осень", 1200, THIS_YEAR, 50.0]]


def task_11():
    records = prepare(11, "Джазовые альбомы этого года", ALBUMS, ALBUMS_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if record[3] == THIS_YEAR and record[2] > 1000 and record[4] >= 50]
    print(f"Альбомы {THIS_YEAR} года тиражом больше 1000 по цене от 50 руб.:")
    if chosen:
        print_table(ALBUMS, chosen)
    else:
        print("  таких альбомов нет")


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


# Вариант 13
CARS = [text_field("Марка", 32), text_field("Производитель (страна)", 32), text_field("Тип", 24),
        int_field("Год выпуска", 1900, 2100), real_field("Цена, руб.", 0, 1000000000)]
CARS_SAMPLE = [["Toyota Camry", "Япония", "седан", 2018, 2100000.0],
               ["Chery Tiggo 4", "Китай", "кроссовер", 2019, 1300000.0],
               ["Lada Vesta", "Россия", "седан", 2023, 1400000.0],
               ["Kia Rio", "Корея", "седан", 2020, 1500000.0],
               ["Haval Jolion", "Китай", "кроссовер", 2021, 1900000.0],
               ["Volkswagen Polo", "Германия", "хэтчбек", 2015, 900000.0]]


def task_13():
    records = prepare(13, "Автомобили старше 5 лет не из Китая", CARS, CARS_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if THIS_YEAR - record[3] >= 5 and record[1].lower() != "китай"]
    print(f"Автомобили {THIS_YEAR - 5} года выпуска и старше, произведённые не в Китае:")
    if chosen:
        print_table(CARS, chosen)
    else:
        print("  таких автомобилей нет")


# Вариант 14
STUDIO = [text_field("Фамилия", 32), text_field("Должность", 48),
          text_field("Образование", 40, EDUCATION), date_field("Дата приёма"),
          text_field("Пол", 4, SEXES)]
STUDIO_SAMPLE = [["Орлов", "инженер", "среднее специальное", date(2015, 3, 12), "м"],
                 ["Белова", "инженер", "высшее", date(2018, 9, 1), "ж"],
                 ["Котов", "оператор", "среднее", date(2020, 2, 17), "м"],
                 ["Зайцева", "инженер видеомонтажа", "среднее", date(2021, 6, 7), "ж"],
                 ["Лебедев", "режиссёр", "высшее", date(2012, 11, 23), "м"]]


def task_14():
    records = prepare(14, "Инженеры без высшего образования", STUDIO, STUDIO_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if "инженер" in record[1].lower() and record[2] != "высшее"]
    print("Инженеры без высшего образования:")
    if chosen:
        print_table(STUDIO, chosen)
    else:
        print("  таких работников нет")


# Вариант 15
STUDENTS = [text_field("Фамилия", 32), text_field("Группа", 16),
            real_field("Средний балл", 2, 5), text_field("Форма", 24, ["бюджет", "контракт"]),
            int_field("Пропусков", 0, 1000)]
STUDENTS_SAMPLE = [["Иванов", "101", 4.8, "контракт", 2], ["Петров", "101", 4.5, "контракт", 4],
                   ["Сидорова", "102", 4.9, "бюджет", 0], ["Кузнецов", "102", 4.7, "контракт", 5],
                   ["Смирнова", "103", 4.3, "контракт", 1]]


def task_15():
    records = prepare(15, "Успевающие студенты-контрактники", STUDENTS, STUDENTS_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if record[3] == "контракт" and record[2] >= 4.5 and record[4] < 5]
    print("Контрактники со средним баллом от 4.5 и меньше 5 пропусков:")
    if chosen:
        print_table(STUDENTS, chosen)
    else:
        print("  таких студентов нет")


# Вариант 16
CAPITAL = "Москва"
FLIGHTS = [text_field("Рейс", 16), text_field("Авиакомпания", 32), text_field("Город", 32),
           time_field("Вылет"), real_field("Цена, руб.", 0, 10000000)]
FLIGHTS_SAMPLE = [["SU 1234", "Аэрофлот", "Москва", 14 * 60 + 30, 8500.0],
                  ["S7 101", "S7 Airlines", "Москва", 12 * 60, 9900.0],
                  ["DP 405", "Победа", "Москва", 18 * 60 + 45, 4500.0],
                  ["UT 263", "Ютэйр", "Сочи", 15 * 60 + 10, 12000.0],
                  ["SU 1500", "Аэрофлот", "Москва", 9 * 60, 15000.0],
                  ["FV 6012", "Россия", "Москва", 20 * 60 + 10, 10200.0]]


def task_16():
    records = prepare(16, "Самый дорогой рейс в столицу после 12:00", FLIGHTS, FLIGHTS_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if record[2].lower() == CAPITAL.lower() and record[3] > 12 * 60]
    if not chosen:
        print("Рейсов в Москву после 12:00 нет")
        return
    print("Самый дорогой рейс в Москву после 12:00:")
    print_card(FLIGHTS, max(chosen, key=lambda record: record[4]))


# Вариант 17
ELECTRONICS = [text_field("Товар", 40), text_field("Категория", 32), text_field("Страна", 24),
               real_field("Цена, руб.", 0, 10000000), int_field("Гарантия, мес.", 0, 240)]
ELECTRONICS_SAMPLE = [["Смартфон Nova", "смартфоны", "Китай", 25990.0, 12],
                      ["Ноутбук Pro 14", "ноутбуки", "Китай", 89990.0, 24],
                      ["Телевизор 55", "телевизоры", "Корея", 64990.0, 36],
                      ["Наушники Air", "аудио", "Китай", 7990.0, 12],
                      ["Холодильник", "крупная техника", "Беларусь", 54990.0, 36],
                      ["Фен Breeze", "мелкая техника", "Россия", 3490.0, 24]]


def task_17():
    records = prepare(17, "Товары с долгой гарантией дороже среднего", ELECTRONICS,
                      ELECTRONICS_SAMPLE)
    if records is None:
        return
    average = sum(record[3] for record in records) / len(records)
    chosen = [record for record in records if record[4] >= 24 and record[3] > average]
    print(f"Средняя цена по магазину: {average:.2f} руб.")
    print("Товары с гарантией от 24 месяцев дороже средней цены:")
    if chosen:
        print_table(ELECTRONICS, chosen)
    else:
        print("  таких товаров нет")


# Вариант 18
PATIENTS = [text_field("Фамилия", 32), int_field("Возраст", 0, 130), text_field("Диагноз", 64),
            date_field("Последний приём"), text_field("Врач", 40)]
PATIENTS_SAMPLE = [["Иванов", 55, "гипертония 2 степени", date(2026, 11, 12), "Смирнова А. В."],
                   ["Петрова", 38, "гипертония", date(2026, 10, 3), "Смирнова А. В."],
                   ["Сидоров", 62, "артериальная гипертония", date(2026, 9, 21), "Орлов Д. С."],
                   ["Кузнецова", 47, "ОРВИ", date(2026, 12, 1), "Орлов Д. С."],
                   ["Морозов", 41, "Гипертония, диабет", date(2026, 8, 14), "Смирнова А. В."]]


def task_18():
    records = prepare(18, "Пациенты старше 40 с гипертонией", PATIENTS, PATIENTS_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if record[1] > 40 and "гипертония" in record[2].lower()]
    print("Пациенты старше 40 лет с гипертонией:")
    if chosen:
        print_table(PATIENTS, chosen)
    else:
        print("  таких пациентов нет")


# Вариант 19
FILMS = [text_field("Фильм", 48), text_field("Жанр", 32), int_field("Длительность, мин", 1, 1000),
         int_field("Год выхода", 1895, 2100), real_field("Билет, руб.", 0, 100000)]
FILMS_SAMPLE = [["Холоп 2", "комедия", 110, 2024, 450.0],
                ["Майор Гром", "боевик", 137, 2021, 400.0],
                ["Бременские музыканты", "комедия", 114, 2024, 500.0],
                ["Иван Васильевич", "комедия", 88, 1973, 250.0],
                ["Самый лучший день", "комедия", 115, 2015, 300.0],
                ["Последний богатырь", "фэнтези", 115, 2021, 420.0]]


def task_19():
    records = prepare(19, "Самая длинная комедия с 2020 года", FILMS, FILMS_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records if "комеди" in record[1].lower() and record[3] >= 2020]
    if not chosen:
        print("Комедий 2020 года и новее нет")
        return
    print("Самая продолжительная комедия, вышедшая не ранее 2020 года:")
    print_card(FILMS, max(chosen, key=lambda record: record[2]))


# Вариант 20
ATHLETES = [text_field("Фамилия", 32), text_field("Вид спорта", 32), int_field("Возраст", 5, 100),
            real_field("Результат", 0, 100000), date_field("Дата соревнования")]
ATHLETES_SAMPLE = [["Иванов", "бег 100 м", 21, 10.52, date(2026, 6, 12)],
                   ["Петров", "бег 100 м", 24, 10.31, date(2026, 6, 12)],
                   ["Сидоров", "прыжки в длину", 20, 7.85, date(2026, 6, 13)],
                   ["Кузнецов", "бег 100 м", 22, 10.47, date(2026, 7, 2)],
                   ["Волков", "бег 200 м", 19, 21.3, date(2026, 7, 2)],
                   ["Морозов", "бег 100 м", 18, 10.9, date(2026, 7, 2)]]


def task_20():
    records = prepare(20, "Лучший бегун на 100 м младше 23 лет", ATHLETES, ATHLETES_SAMPLE)
    if records is None:
        return
    chosen = [record for record in records
              if contains_words(record[1], "бег", "100") and record[2] < 23]
    if not chosen:
        print("Бегунов на 100 м младше 23 лет нет")
        return
    print("Лучший результат в беге на 100 м среди спортсменов младше 23 лет:")
    print_card(ATHLETES, min(chosen, key=lambda record: record[3]))


TASKS = {
    "1": ("Товары: общая и средняя стоимость", task_01),
    "2": ("Склад: самый дорогой товар", task_02),
    "3": ("Завод: зарплата слесарей", task_03),
    "4": ("Мониторы от 19 дюймов", task_04),
    "5": ("Телевизоры Samsung больше 32 дюймов", task_05),
    "6": ("Самый производительный компьютер", task_06),
    "7": ("Компьютеры Asus быстрее 2 ГГц", task_07),
    "8": ("Лучший нападающий за 5 игр", task_08),
    "9": ("Книги со словом «Убийство»", task_09),
    "10": ("Пенсия в этом году", task_10),
    "11": ("Джазовые альбомы этого года", task_11),
    "12": ("Молодые сотрудники с высокой зарплатой", task_12),
    "13": ("Автомобили старше 5 лет не из Китая", task_13),
    "14": ("Инженеры без высшего образования", task_14),
    "15": ("Успевающие контрактники", task_15),
    "16": ("Дорогой рейс в столицу после 12:00", task_16),
    "17": ("Долгая гарантия и цена выше средней", task_17),
    "18": ("Пациенты с гипертонией старше 40", task_18),
    "19": ("Самая длинная комедия с 2020 года", task_19),
    "20": ("Лучший бегун на 100 м младше 23 лет", task_20),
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
