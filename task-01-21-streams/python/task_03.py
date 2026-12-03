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

EQUATION_EPS = 1e-12


def read_coefficient(name):
    while True:
        line = read_line(f"Коэффициент {name}: ")
        if line is None:
            return None
        value = parse_float(line)
        if value is not None:
            return value
        print("Ошибка: нужно число")


def without_negative_zero(value):
    """Убирает "-0.0000", когда результат равен нулю."""
    return 0.0 if value == 0.0 else value


def solve_linear(b, c):
    print("a = 0, уравнение линейное: bx + c = 0")
    if abs(b) < EQUATION_EPS:
        print("Решение — любое число" if abs(c) < EQUATION_EPS else "Решений нет")
        return
    print(f"x = {without_negative_zero(-c / b):.4f}")


def solve_quadratic(a, b, c):
    d = b * b - 4 * a * c
    print(f"Дискриминант D = {without_negative_zero(d):.4f}")
    if d > EQUATION_EPS:
        sqrt_d = math.sqrt(d)
        print("D > 0, два действительных корня")
        print(f"x1 = {without_negative_zero((-b + sqrt_d) / (2 * a)):.4f}")
        print(f"x2 = {without_negative_zero((-b - sqrt_d) / (2 * a)):.4f}")
    elif d >= -EQUATION_EPS:
        print("D = 0, один корень")
        print(f"x = {without_negative_zero(-b / (2 * a)):.4f}")
    else:
        re_part = without_negative_zero(-b / (2 * a))
        im_part = math.sqrt(-d) / (2 * abs(a))
        print("D < 0, действительных корней нет, комплексные корни:")
        print(f"x1 = {re_part:.4f} + {im_part:.4f}i")
        print(f"x2 = {re_part:.4f} - {im_part:.4f}i")


def task_03():
    print("Уравнение ax^2 + bx + c = 0")
    coefficients = []
    for name in "abc":
        value = read_coefficient(name)
        if value is None:
            return
        coefficients.append(value)
    a, b, c = coefficients

    # Аналог fixed + setprecision(4): формат ".4f"
    print()
    print(f"{a:.4f}x^2 + ({b:.4f})x + ({c:.4f}) = 0")
    if abs(a) < EQUATION_EPS:
        solve_linear(b, c)
    else:
        solve_quadratic(a, b, c)

if __name__ == "__main__":
    task_03()
