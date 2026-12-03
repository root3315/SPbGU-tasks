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

if __name__ == "__main__":
    task_21()
