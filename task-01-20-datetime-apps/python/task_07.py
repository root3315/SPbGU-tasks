from datetime import date, datetime, timedelta

LINE = "=" * 56
SECONDS_IN_DAY = 24 * 60 * 60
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


def read_time(prompt, with_seconds):
    value = parse_time(read_text(prompt), with_seconds)
    if value is None:
        print("Ошибка! Нужно время в виде " + ("ЧЧ:ММ:СС" if with_seconds else "ЧЧ:ММ"))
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


def format_12_hour(seconds, am, pm):
    """ЧЧ:ММ по 12-часовой шкале: 00:30 -> 12:30 am, 12:05 -> 12:05 pm."""
    hours, minutes = seconds // 3600, seconds % 3600 // 60
    suffix = am if hours < 12 else pm
    return f"{(hours + 11) % 12 + 1}:{minutes:02}{suffix}"


# Вариант 7
def task_07_1():
    print_title("Вариант 7. Задача 1: 12-часовой формат с am/pm")
    value = read_time("Время (ЧЧ:ММ): ", False)
    if value is None:
        return
    print(f"Результат: {format_12_hour(value, ' am', ' pm')}")


def task_07_2():
    print_title("Вариант 7. Задача 2: время до старта корабля")
    launch = read_datetime("Дата и время старта (ДД.ММ.ГГГГ ЧЧ:ММ:СС): ", True, *NOW_YEARS)
    if launch is None:
        return

    current = now()
    print(f"Сейчас: {format_datetime(current)}")
    if launch <= current:
        print("Старт уже состоялся")
        return
    months = full_months_between(current, launch)
    rest = seconds_between(add_months(current, months), launch)
    print("До старта осталось:")
    print(f"  месяцев: {months}")
    print(f"  дней:    {rest // SECONDS_IN_DAY}")
    print(f"  часов:   {rest % SECONDS_IN_DAY // 3600}")
    print(f"  минут:   {rest % 3600 // 60}")
    print(f"  секунд:  {rest % 60}")


def task_07():
    task_07_1()
    task_07_2()


if __name__ == "__main__":
    task_07()
