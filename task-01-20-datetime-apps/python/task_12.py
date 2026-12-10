from datetime import date

LINE = "=" * 56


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


def parse_time(text, with_seconds):
    """Секунды от начала суток для ЧЧ:ММ:СС (или ЧЧ:ММ); None, если время неверное."""
    parts = parse_parts(text, ":", 3 if with_seconds else 2)
    if parts is None:
        return None
    hours, minutes = parts[0], parts[1]
    seconds = parts[2] if with_seconds else 0
    if hours > 23 or minutes > 59 or seconds > 59:
        return None
    return hours * 3600 + minutes * 60 + seconds


def parse_time_ms(text):
    """Миллисекунды от начала суток для ЧЧ:ММ:СС.ммм; None, если время неверное."""
    parts = text.split(".")
    if len(parts) != 2 or len(parts[1]) != 3 or not is_number(parts[1]):
        return None
    seconds = parse_time(parts[0], True)
    if seconds is None:
        return None
    return seconds * 1000 + int(parts[1])


def read_date(prompt, min_year=1, max_year=9999):
    value = parse_date(read_text(prompt), min_year, max_year)
    if value is None:
        print(f"Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от {min_year} до {max_year}")
    return value


def read_time_ms(prompt):
    value = parse_time_ms(read_text(prompt))
    if value is None:
        print("Ошибка! Нужно время в виде ЧЧ:ММ:СС.ммм")
    return value


def day_of_year(day):
    """Сколько дней прошло от 1 января до даты: у 1 января — 0."""
    return (day - date(day.year, 1, 1)).days


# Вариант 12
def task_12_1():
    print_title("Вариант 12. Задача 1: миллисекунды между значениями времени")
    first = read_time_ms("Первое время (ЧЧ:ММ:СС.ммм): ")
    if first is None:
        return
    second = read_time_ms("Второе время (ЧЧ:ММ:СС.ммм): ")
    if second is None:
        return
    print(f"Между значениями {abs(second - first)} мс")


def task_12_2():
    print_title("Вариант 12. Задача 2: парламентские каникулы")
    value = read_date("Дата начала каникул (ДД.ММ.ГГГГ): ")
    if value is None:
        return

    passed = day_of_year(value)
    left = (date(value.year, 12, 31) - value).days
    print(f"Полных недель от начала года: {passed // 7}")
    print(f"Дней до конца года: {left}")


def task_12():
    task_12_1()
    task_12_2()


if __name__ == "__main__":
    task_12()
