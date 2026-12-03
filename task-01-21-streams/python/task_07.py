import re


WHITESPACE = " \t\n\v\f\r"  # те же символы, что пропускает оператор >> в C++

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
    text = text.strip(WHITESPACE)
    if not INT_PATTERN.fullmatch(text):
        return None
    value = int(text)
    return value if INT_MIN <= value <= INT_MAX else None

def read_file_name(prompt, default_name):
    """Имя файла; пустой ввод — имя по умолчанию."""
    name = read_line(f"{prompt} (Enter — {default_name}): ")
    if name is None:
        return None
    return trim(name) or default_name

def task_07():
    file_name = read_file_name("Файл с числами", "numbers.txt")
    if file_name is None:
        return
    try:
        with open(file_name, encoding="utf-8") as in_file:
            words = in_file.read().split()
    except OSError:
        print(f"Не удалось открыть файл {file_name}")
        return

    numbers = []
    for word in words:
        value = parse_int(word)
        if value is None:
            print(f"Пропущено не целое число: {word}")
        else:
            numbers.append(value)

    if not numbers:
        print("В файле нет целых чисел")
        return
    print(f"Чисел:    {len(numbers)}")
    print(f"Сумма:    {sum(numbers)}")
    print(f"Минимум:  {min(numbers)}")
    print(f"Максимум: {max(numbers)}")

if __name__ == "__main__":
    task_07()
