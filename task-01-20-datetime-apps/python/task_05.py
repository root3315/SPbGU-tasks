from datetime import date

LINE = "=" * 56
SECONDS_IN_DAY = 24 * 60 * 60
MONTHS = ["Январь", "Февраль", "Март", "Апрель", "Май", "Июнь",
          "Июль", "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"]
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


def read_date(prompt, min_year=1, max_year=9999):
    value = parse_date(read_text(prompt), min_year, max_year)
    if value is None:
        print(f"Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от {min_year} до {max_year}")
    return value


def read_time(prompt, with_seconds):
    value = parse_time(read_text(prompt), with_seconds)
    if value is None:
        print("Ошибка! Нужно время в виде " + ("ЧЧ:ММ:СС" if with_seconds else "ЧЧ:ММ"))
    return value


# Вариант 5
def task_05_1():
    print_title("Вариант 5. Задача 1: день, день недели, месяц, год")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"Результат: {value.day} {WEEKDAYS[value.weekday()]} "
          f"{MONTHS[value.month - 1]} {value.year:04}")


def task_05_2():
    print_title("Вариант 5. Задача 2: бег на 3000 м")
    start = read_time("Время старта (ЧЧ:ММ:СС): ", True)
    if start is None:
        return
    finish = read_time("Время финиша (ЧЧ:ММ:СС): ", True)
    if finish is None:
        return

    seconds = (finish - start) % SECONDS_IN_DAY  # забег мог пройти через полночь
    if seconds == 0:
        print("Ошибка! Время финиша совпадает со стартом")
        return
    print(f"Дистанция пройдена за {seconds} с")
    print(f"Средняя скорость: {3000 / seconds:.2f} м/с")


def task_05():
    task_05_1()
    task_05_2()


if __name__ == "__main__":
    task_05()
