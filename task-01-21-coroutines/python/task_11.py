import re


def read_line(prompt):
    """Читает строку целиком; None, если ввод закрыт."""
    try:
        line = input(prompt)
    except EOFError:
        print()
        return None
    if line.endswith("\r"):
        line = line[:-1]
    return line


def trim(text):
    return text.strip(" \t")


INT_PATTERN = re.compile(r"[+-]?[0-9]+")
INT_MIN, INT_MAX = -2**31, 2**31 - 1


def parse_int(text):
    """Целое число, как его читает поток >> int: строка целиком, диапазон int."""
    text = text.strip(" \t\n\v\f\r")
    if not INT_PATTERN.fullmatch(text):
        return None
    value = int(text)
    return value if INT_MIN <= value <= INT_MAX else None


def read_int_or(prompt, default, min_value, max_value):
    """Целое число из диапазона; пустой ввод — значение по умолчанию; None — ввод закрыт."""
    while True:
        line = read_line(f"{prompt} (Enter — {default}): ")
        if line is None:
            return None
        if not trim(line):
            return default
        value = parse_int(line)
        if value is not None and min_value <= value <= max_value:
            return value
        print(f"Ошибка: нужно целое число от {min_value} до {max_value}")


def read_text_or(prompt, default):
    """Строка; пустой ввод — текст по умолчанию; None — ввод закрыт."""
    text = read_line(f"{prompt} (Enter — {default}): ")
    if text is None:
        return None
    return trim(text) or default


VIRTUAL_LINES = 1000000
BUFFER_WORDS = ["данные", "ошибка", "запрос", "ответ", "кэш", "таймер", "поток"]


def virtual_buffer(line_count, counter):
    """Виртуальный буфер на миллион строк: строка создаётся, только когда её запросили."""
    for i in range(1, line_count + 1):
        counter[0] += 1
        yield f"строка {i}: {BUFFER_WORDS[i % 7]} {BUFFER_WORDS[(3 * i + 1) % 7]}"


def grep_lines(lines, needle):
    """Фильтр поверх другого генератора: пропускает строки с подстрокой."""
    for line in lines:
        if needle in line:
            yield line


def task_11():
    needle = read_text_or("Подстрока", "ошибка")
    if needle is None:
        return
    limit = read_int_or("Сколько совпадений нужно", 3, 1, 100)
    if limit is None:
        return

    print()
    produced = [0]
    found = 0
    for line in grep_lines(virtual_buffer(VIRTUAL_LINES, produced), needle):
        print(f"  {line}")
        found += 1
        if found == limit:
            break
    print(f"Найдено: {found}, прочитано строк: {produced[0]} из {VIRTUAL_LINES}")


if __name__ == "__main__":
    task_11()
