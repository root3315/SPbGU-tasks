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

class WordReader:
    """Читает ввод по словам, как cin >>: строка запрашивается, только когда слова кончились."""

    def __init__(self):
        self.words = []

    def next_word(self):
        while not self.words:
            try:
                line = input()
            except EOFError:
                return None
            self.words = line.split()
        return self.words.pop(0)

    def ignore_line(self):
        """Аналог cin.ignore(..., '\\n'): остаток строки выбрасывается."""
        self.words = []


def task_04():
    print("Вводите целые числа через пробел или Enter.")
    print("Буквы, дробь или слишком большое число останавливают ввод.")

    reader = WordReader()
    numbers = []
    while True:
        print(f"Число #{len(numbers) + 1}: ", end="", flush=True)
        word = reader.next_word()
        if word is None:
            print()
            break
        value = parse_int(word)
        if value is not None:
            numbers.append(value)
            continue

        # В Python нет флагов потока: ошибку сообщает parse_int, а сброс — это ignore_line
        print("Ошибка ввода: cin.fail() = 1")
        reader.ignore_line()
        print("Сброс: cin.clear() и cin.ignore(), cin.good() = 1")
        answer = read_line("Продолжить ввод? (y/n): ")
        if answer is None or trim(answer) not in ("y", "Y"):
            break

    print()
    print(f"Введено чисел: {len(numbers)}")
    if numbers:
        print("Числа: " + " ".join(str(number) for number in numbers))
        print(f"Сумма: {sum(numbers)}")

if __name__ == "__main__":
    task_04()
