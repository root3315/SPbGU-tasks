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


# Вариант 8
def task_08_1():
    print_title("Вариант 8. Задача 1: минуты от начала суток")
    value = read_time("Время (ЧЧ:ММ): ", False)
    if value is None:
        return
    print(f"От начала суток прошло {value // 60} мин")


def task_08_2():
    print_title("Вариант 8. Задача 2: победитель гонки")
    first = read_time_ms("Финиш первого автомобиля (ЧЧ:ММ:СС.ммм): ")
    if first is None:
        return
    second = read_time_ms("Финиш второго автомобиля (ЧЧ:ММ:СС.ммм): ")
    if second is None:
        return

    if first == second:
        print("Автомобили финишировали одновременно")
        return
    winner = 1 if first < second else 2
    print(f"Победил автомобиль {winner}")
    print(f"Разрыв: {abs(second - first)} мс")


def task_08():
    task_08_1()
    task_08_2()


if __name__ == "__main__":
    task_08()
