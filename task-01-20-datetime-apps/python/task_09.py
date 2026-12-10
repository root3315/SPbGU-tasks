from datetime import datetime

LINE = "=" * 56
SECONDS_IN_DAY = 24 * 60 * 60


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


def parse_time_ms(text):
    """Миллисекунды от начала суток для ЧЧ:ММ:СС.ммм; None, если время неверное."""
    parts = text.split(".")
    if len(parts) != 2 or len(parts[1]) != 3 or not is_number(parts[1]):
        return None
    seconds = parse_time(parts[0], True)
    if seconds is None:
        return None
    return seconds * 1000 + int(parts[1])


def read_time(prompt, with_seconds):
    value = parse_time(read_text(prompt), with_seconds)
    if value is None:
        print("Ошибка! Нужно время в виде " + ("ЧЧ:ММ:СС" if with_seconds else "ЧЧ:ММ"))
    return value


def read_time_ms(prompt):
    value = parse_time_ms(read_text(prompt))
    if value is None:
        print("Ошибка! Нужно время в виде ЧЧ:ММ:СС.ммм")
    return value


def seconds_of_day(moment):
    return moment.hour * 3600 + moment.minute * 60 + moment.second


def format_time(seconds):
    return f"{seconds // 3600:02}:{seconds % 3600 // 60:02}:{seconds % 60:02}"


# Вариант 9
def task_09_1():
    print_title("Вариант 9. Задача 1: составляющие времени")
    value = read_time_ms("Время (ЧЧ:ММ:СС.ммм): ")
    if value is None:
        return
    print(f"Часы: {value // 3600000}")
    print(f"Минуты: {value % 3600000 // 60000}")
    print(f"Секунды: {value % 60000 // 1000}")
    print(f"Миллисекунды: {value % 1000}")


def task_09_2():
    print_title("Вариант 9. Задача 2: будильник")
    alarm = read_time("Время сигнала (ЧЧ:ММ): ", False)
    if alarm is None:
        return

    current = now()
    left = (alarm - seconds_of_day(current)) % SECONDS_IN_DAY or SECONDS_IN_DAY
    print(f"Сейчас: {format_time(seconds_of_day(current))}")
    print(f"До сигнала осталось {(left + 59) // 60} мин")  # неполная минута считается целой
    print(f"Сигнал начнётся на {alarm // 60 + 1}-й минуте от начала суток")


def task_09():
    task_09_1()
    task_09_2()


if __name__ == "__main__":
    task_09()
