from datetime import date, datetime, timedelta

LINE = "=" * 56
WEEKDAYS = ["Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота", "Воскресенье"]


def print_title(title):
    print(LINE)
    print(title)
    print(LINE)


def read_text(prompt):
    return input(prompt).strip(" \t\r\n")


def is_number(text):
    return 0 < len(text) <= 9 and all("0" <= char <= "9" for char in text)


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


def read_int(prompt, low, high):
    text = read_text(prompt)
    if not is_number(text) or not low <= int(text) <= high:
        print(f"Ошибка! Нужно целое число от {low} до {high}")
        return None
    return int(text)


def seconds_of_day(moment):
    return moment.hour * 3600 + moment.minute * 60 + moment.second


def format_date(day):
    return f"{day.day:02}.{day.month:02}.{day.year:04}"


def format_time(seconds):
    return f"{seconds // 3600:02}:{seconds % 3600 // 60:02}:{seconds % 60:02}"


def format_time_ms(ms):
    return f"{format_time(ms // 1000)}.{ms % 1000:03}"


def format_datetime_ms(moment):
    ms = seconds_of_day(moment) * 1000 + moment.microsecond // 1000
    return f"{format_date(moment.date())} {format_time_ms(ms)}"


# Вариант 2
def task_02_1():
    print_title("Вариант 2. Задача 1: дата из года, месяца и дня")
    year = read_int("Год: ", 1, 9999)
    if year is None:
        return
    month = read_int("Месяц: ", 1, 12)
    if month is None:
        return
    day = read_int("День: ", 1, 31)
    if day is None:
        return

    value = make_date(year, month, day)
    if value is None:
        print(f"Ошибка! В месяце {month} года {year} только {days_in_month(year, month)} дн.")
        return
    print(f"Дата: {format_date(value)}, {WEEKDAYS[value.weekday()]}")


def task_02_2():
    print_title("Вариант 2. Задача 2: время работы программы")
    start = datetime.now()
    input("Программа работает. Нажмите Enter, чтобы закрыть её...")
    end = datetime.now()

    print(f"Начало работы:    {format_datetime_ms(start)}")
    print(f"Окончание работы: {format_datetime_ms(end)}")
    print(f"Длительность работы: {(end - start) // timedelta(milliseconds=1)} мс")


def task_02():
    task_02_1()
    task_02_2()


if __name__ == "__main__":
    task_02()
