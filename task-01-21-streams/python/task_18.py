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

def split_tokens(line, delimiter):
    """Делит строку по разделителю так же, как getline(stream, token, delimiter)."""
    tokens = line.split(delimiter)
    if tokens[-1] == "":
        tokens.pop()  # getline не выдаёт пустой токен после последнего разделителя
    return [trim(token) for token in tokens]


def print_person_record(line):
    tokens = split_tokens(line, ";")
    if len(tokens) != 3:
        print(f"Ошибка: нужно 3 поля, найдено {len(tokens)}")
        return
    age = parse_int(tokens[1])
    if age is None or not 0 <= age <= 150:
        print(f'Ошибка: возраст "{tokens[1]}" не число от 0 до 150')
        return
    print(f"  Имя:     {tokens[0]}")
    print(f"  Возраст: {age}")
    print(f"  Город:   {tokens[2]}")


def task_18():
    print("Строки вида Имя;Возраст;Город, пустая строка — конец")
    while True:
        line = read_line("> ")
        if line is None or not trim(line):
            break
        print_person_record(line)

if __name__ == "__main__":
    task_18()
