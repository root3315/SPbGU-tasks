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

def read_file_line(line):
    """Строка файла без перевода строки в конце."""
    return line[:-1] if line.endswith("\n") else line

LINES_FILE = "lines.txt"
LINES_COUNT = 5


def task_06():
    try:
        out_file = open(LINES_FILE, "w", encoding="utf-8")
    except OSError:
        print(f"Не удалось создать файл {LINES_FILE}")
        return
    with out_file:
        print(f"Введите {LINES_COUNT} строк")
        for i in range(1, LINES_COUNT + 1):
            line = read_line(f"Строка {i}: ")
            if line is None:
                break
            out_file.write(line + "\n")

    try:
        in_file = open(LINES_FILE, encoding="utf-8")
    except OSError:
        print(f"Не удалось открыть файл {LINES_FILE}")
        return
    with in_file:
        print()
        print(f"Содержимое файла {LINES_FILE}:")
        for number, line in enumerate(in_file, start=1):
            print(f"{number:>3}. {read_file_line(line)}")

if __name__ == "__main__":
    task_06()
