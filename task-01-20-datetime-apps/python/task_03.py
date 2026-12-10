from datetime import date

LINE = "=" * 56
MONTHS = ["Январь", "Февраль", "Март", "Апрель", "Май", "Июнь",
          "Июль", "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"]


def print_title(title):
    print(LINE)
    print(title)
    print(LINE)


def read_text(prompt):
    return input(prompt).strip(" \t\r\n")


def is_number(text):
    return 0 < len(text) <= 9 and all("0" <= char <= "9" for char in text)


def parse_parts(text, separator, count):
    """Делит строку на count целых неотрицательных чисел; None, если не получилось."""
    parts = text.split(separator)
    if len(parts) != count or not all(is_number(part) for part in parts):
        return None
    return [int(part) for part in parts]


def is_leap(year):
    return (year % 4 == 0 and year % 100 != 0) or year % 400 == 0


def days_in_month(year, month):
    days = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
    return 29 if month == 2 and is_leap(year) else days[month - 1]


def make_date(year, month, day, min_year=1, max_year=9999):
    """Дата из чисел; None, если такой даты нет."""
    if not min_year <= year <= max_year or not 1 <= month <= 12:
        return None
    if not 1 <= day <= days_in_month(year, month):
        return None
    return date(year, month, day)


def parse_date(text, min_year=1, max_year=9999):
    parts = parse_parts(text, ".", 3)
    if parts is None:
        return None
    day, month, year = parts
    return make_date(year, month, day, min_year, max_year)


def read_date(prompt, min_year=1, max_year=9999):
    value = parse_date(read_text(prompt), min_year, max_year)
    if value is None:
        print(f"Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от {min_year} до {max_year}")
    return value


def day_of_year(day):
    """Сколько дней прошло от 1 января до даты: у 1 января — 0."""
    return (day - date(day.year, 1, 1)).days


# Вариант 3
def task_03_1():
    print_title("Вариант 3. Задача 1: дата с названием месяца")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"Результат: {value.day:02} {MONTHS[value.month - 1]} {value.year % 100:02}")


def task_03_2():
    print_title("Вариант 3. Задача 2: отчётный квартал")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"Квартал: {(value.month - 1) // 3 + 1}")
    print(f"Прошло дней от начала года: {day_of_year(value)}")


def task_03():
    task_03_1()
    task_03_2()


if __name__ == "__main__":
    task_03()
