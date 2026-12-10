from datetime import datetime, timedelta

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


def read_int(prompt, low, high):
    text = read_text(prompt)
    if not is_number(text) or not low <= int(text) <= high:
        print(f"Ошибка! Нужно целое число от {low} до {high}")
        return None
    return int(text)


def read_time(prompt, with_seconds):
    value = parse_time(read_text(prompt), with_seconds)
    if value is None:
        print("Ошибка! Нужно время в виде " + ("ЧЧ:ММ:СС" if with_seconds else "ЧЧ:ММ"))
    return value


def seconds_of_day(moment):
    return moment.hour * 3600 + moment.minute * 60 + moment.second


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


# Вариант 10
def task_10_1():
    print_title("Вариант 10. Задача 1: 12-часовой формат с a/p")
    value = read_time("Время (ЧЧ:ММ): ", False)
    if value is None:
        return
    print(f"Результат: {format_12_hour(value, 'a', 'p')}")


def task_10_2():
    print_title("Вариант 10. Задача 2: микроволновая печь")
    minutes = read_int("Время разогрева, мин: ", 1, 99)
    if minutes is None:
        return

    start = now()
    print(f"Старт: {format_datetime(start)}")
    print(f"Разогрев завершится: {format_datetime(start + timedelta(minutes=minutes))}")


def task_10():
    task_10_1()
    task_10_2()


if __name__ == "__main__":
    task_10()
