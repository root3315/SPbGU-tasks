from datetime import date, datetime, timedelta

LINE = "=" * 56
NOW_YEARS = (1900, 2100)  # допустимые годы для расчётов от текущего момента
WEEKDAYS = ["Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота", "Воскресенье"]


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


def parse_datetime(text, with_seconds, min_year, max_year):
    parts = text.split()
    if len(parts) != 2:
        return None
    day = parse_date(parts[0], min_year, max_year)
    seconds = parse_time(parts[1], with_seconds)
    if day is None or seconds is None:
        return None
    return make_datetime(day, seconds)


def read_date(prompt, min_year=1, max_year=9999):
    value = parse_date(read_text(prompt), min_year, max_year)
    if value is None:
        print(f"Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от {min_year} до {max_year}")
    return value


def read_datetime(prompt, with_seconds, min_year, max_year):
    value = parse_datetime(read_text(prompt), with_seconds, min_year, max_year)
    if value is None:
        form = "ДД.ММ.ГГГГ ЧЧ:ММ:СС" if with_seconds else "ДД.ММ.ГГГГ ЧЧ:ММ"
        print(f"Ошибка! Нужны дата и время в виде {form}, год от {min_year} до {max_year}")
    return value


def make_datetime(day, seconds):
    return datetime(day.year, day.month, day.day) + timedelta(seconds=seconds)


def add_months(moment, months):
    """Сдвиг на months месяцев; 31-е число в коротком месяце становится последним днём."""
    index = moment.year * 12 + moment.month - 1 + months
    year, month = index // 12, index % 12 + 1
    return moment.replace(year=year, month=month, day=min(moment.day, days_in_month(year, month)))


def format_date(day):
    return f"{day.day:02}.{day.month:02}.{day.year:04}"


# Вариант 13
def task_13_1():
    print_title("Вариант 13. Задача 1: часы от начала месяца")
    moment = read_datetime("Дата и время (ДД.ММ.ГГГГ ЧЧ:ММ): ", False, 1, 9999)
    if moment is None:
        return
    hours = (moment.day - 1) * 24 + moment.hour
    print(f"От начала месяца прошло полных часов: {hours}")


def task_13_2():
    print_title("Вариант 13. Задача 2: юбилейные даты")
    birth = read_date("Дата рождения (ДД.ММ.ГГГГ): ", *NOW_YEARS)
    if birth is None:
        return

    print("Возраст  Дата        День недели")
    for age in range(5, 101, 5):
        jubilee = add_months(birth, age * 12)
        number = jubilee.isoweekday()
        print(f"{age:>7}  {format_date(jubilee)}  {number} ({WEEKDAYS[number - 1]})")


def task_13():
    task_13_1()
    task_13_2()


if __name__ == "__main__":
    task_13()
