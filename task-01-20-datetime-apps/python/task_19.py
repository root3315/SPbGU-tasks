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


def format_hm(seconds):
    return f"{seconds // 3600:02}:{seconds % 3600 // 60:02}"


def compare_times(variant):
    print_title(f"Вариант {variant}. Задача 1: более раннее время суток")
    first = read_time("Первое время (ЧЧ:ММ): ", False)
    if first is None:
        return
    second = read_time("Второе время (ЧЧ:ММ): ", False)
    if second is None:
        return

    if first < second:
        print(f"Раньше первое время: {format_hm(first)}")
    elif second < first:
        print(f"Раньше второе время: {format_hm(second)}")
    else:
        print(f"Значения совпадают: {format_hm(first)}")


# Вариант 19
def task_19_2():
    print_title("Вариант 19. Задача 2: техническое обслуживание")
    planned = read_date("Плановая дата ТО (ДД.ММ.ГГГГ): ")
    if planned is None:
        return
    text = read_text("Текущая дата (ДД.ММ.ГГГГ, Enter — сегодня): ")
    current = date.today() if text == "" else parse_date(text)
    if current is None:
        print("Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от 1 до 9999")
        return

    days = (planned - current).days
    if days > 0:
        print(f"Срок ещё не наступил: до ТО {days} дн.")
    elif days == 0:
        print("Обслуживание назначено на сегодня")
    else:
        print(f"Срок просрочен на {-days} дн.")


def task_19():
    compare_times(19)
    task_19_2()


if __name__ == "__main__":
    task_19()
