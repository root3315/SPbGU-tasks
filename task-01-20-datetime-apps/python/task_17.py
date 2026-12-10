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


# Вариант 17
def task_17_2():
    print_title("Вариант 17. Задача 2: контроль доступа")
    opening = read_time("Начало пропускного режима (ЧЧ:ММ): ", False)
    if opening is None:
        return
    closing = read_time("Окончание пропускного режима (ЧЧ:ММ): ", False)
    if closing is None:
        return
    arrival = read_time("Время прибытия (ЧЧ:ММ): ", False)
    if arrival is None:
        return

    if opening == closing:
        allowed = True  # режим круглосуточный
    elif opening < closing:
        allowed = opening <= arrival <= closing
    else:
        allowed = arrival >= opening or arrival <= closing  # режим через полночь
    print("Вход разрешён" if allowed else "Вход запрещён")


def task_17():
    compare_times(17)
    task_17_2()


if __name__ == "__main__":
    task_17()
