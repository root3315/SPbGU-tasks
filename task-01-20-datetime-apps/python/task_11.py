from datetime import date, datetime, timedelta

LINE = "=" * 56
NOW_YEARS = (1900, 2100)  # допустимые годы для расчётов от текущего момента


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


def seconds_of_day(moment):
    return moment.hour * 3600 + moment.minute * 60 + moment.second


def seconds_between(start, end):
    return int((end - start).total_seconds())


def day_of_year(day):
    """Сколько дней прошло от 1 января до даты: у 1 января — 0."""
    return (day - date(day.year, 1, 1)).days


def format_date(day):
    return f"{day.day:02}.{day.month:02}.{day.year:04}"


def format_time(seconds):
    return f"{seconds // 3600:02}:{seconds % 3600 // 60:02}:{seconds % 60:02}"


def format_datetime(moment):
    return f"{format_date(moment.date())} {format_time(seconds_of_day(moment))}"


# Вариант 11
def task_11_1():
    print_title("Вариант 11. Задача 1: дни от начала года")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"От начала {value.year} года до {format_date(value)} прошло {day_of_year(value)} дн.")


def task_11_2():
    print_title("Вариант 11. Задача 2: визит к доктору")
    visit = read_datetime("Дата и время визита (ДД.ММ.ГГГГ ЧЧ:ММ): ", False, *NOW_YEARS)
    if visit is None:
        return

    current = now()
    print(f"Сейчас: {format_datetime(current)}")
    if visit <= current:
        print("Время визита уже прошло")
        return
    left = seconds_between(current, visit)
    half = "в первой половине дня (до 12:00)" if visit.hour < 12 else "во второй половине дня"
    print(f"До визита осталось {left // 3600} ч {left % 3600 // 60} мин")
    print(f"Визит {half}")


def task_11():
    task_11_1()
    task_11_2()


if __name__ == "__main__":
    task_11()
