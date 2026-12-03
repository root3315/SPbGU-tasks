import math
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

FLOAT_PATTERN = re.compile(r"[+-]?([0-9]+\.?[0-9]*|\.[0-9]+)([eE][+-]?[0-9]+)?")


def parse_float(text):
    """Вещественное число, как его читает поток >> double."""
    text = text.strip(WHITESPACE)
    if not FLOAT_PATTERN.fullmatch(text):
        return None
    value = float(text)
    return value if math.isfinite(value) else None

def fmt_g(value):
    """Вывод double так же, как cout << value без настроек (формат %g)."""
    return f"{value:g}"

def task_17():
    line = read_line("Введите числа через пробел:\n")
    if line is None:
        return

    total = 0.0
    count = 0
    for word in line.split():  # аналог istringstream >> word
        value = parse_float(word)
        if value is None:
            print(f"Пропущено не число: {word}")
        else:
            total += value
            count += 1

    if count == 0:
        print("Чисел нет")
        return
    print(f"Чисел:   {count}")
    print(f"Сумма:   {fmt_g(total)}")
    print(f"Среднее: {total / count:.3f}")

if __name__ == "__main__":
    task_17()
