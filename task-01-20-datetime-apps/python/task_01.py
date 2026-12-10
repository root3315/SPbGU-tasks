from datetime import date, datetime, timedelta

LINE = "=" * 56


def print_title(title):
    print(LINE)
    print(title)
    print(LINE)


def now():
    return datetime.now().replace(microsecond=0)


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


def read_int(prompt, low, high):
    text = read_text(prompt)
    if not is_number(text) or not low <= int(text) <= high:
        print(f"Ошибка! Нужно целое число от {low} до {high}")
        return None
    return int(text)


def read_date(prompt, min_year=1, max_year=9999):
    value = parse_date(read_text(prompt), min_year, max_year)
    if value is None:
        print(f"Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от {min_year} до {max_year}")
    return value


def seconds_of_day(moment):
    return moment.hour * 3600 + moment.minute * 60 + moment.second


def add_months(moment, months):
    """Сдвиг на months месяцев; 31-е число в коротком месяце становится последним днём."""
    index = moment.year * 12 + moment.month - 1 + months
    year, month = index // 12, index % 12 + 1
    return moment.replace(year=year, month=month, day=min(moment.day, days_in_month(year, month)))


def full_months_between(start, end):
    """Число полных месяцев от start до end (start не позже end)."""
    months = (end.year - start.year) * 12 + end.month - start.month
    if add_months(start, months) > end:
        months -= 1
    return months


def format_date(day):
    return f"{day.day:02}.{day.month:02}.{day.year:04}"


def format_time(seconds):
    return f"{seconds // 3600:02}:{seconds % 3600 // 60:02}:{seconds % 60:02}"


def format_datetime(moment):
    return f"{format_date(moment.date())} {format_time(seconds_of_day(moment))}"


# Вариант 1
def task_01_1():
    print_title("Вариант 1. Задача 1: месяцы между двумя датами")
    first = read_date("Первая дата (ДД.ММ.ГГГГ): ")
    if first is None:
        return
    second = read_date("Вторая дата (ДД.ММ.ГГГГ): ")
    if second is None:
        return

    start, end = min(first, second), max(first, second)
    print(f"Полных месяцев между {format_date(start)} и {format_date(end)}: "
          f"{full_months_between(start, end)}")


def task_01_2():
    print_title("Вариант 1. Задача 2: таймер стиральной машины")
    duration = read_int("Длительность стирки, мин: ", 1, 600)
    if duration is None:
        return

    start = now()
    print(f"Пуск: {format_datetime(start)}")
    print(f"Окончание стирки: {format_datetime(start + timedelta(minutes=duration))}")


def task_01():
    task_01_1()
    task_01_2()


if __name__ == "__main__":
    task_01()
