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

def trim(text):
    return text.strip(" \t")

def read_file_name(prompt, default_name):
    """Имя файла; пустой ввод — имя по умолчанию."""
    name = read_line(f"{prompt} (Enter — {default_name}): ")
    if name is None:
        return None
    return trim(name) or default_name

def task_09():
    in_name = read_file_name("Исходный файл", "input.txt")
    if in_name is None:
        return
    try:
        with open(in_name, encoding="utf-8") as in_file:
            lines = [read_file_line(line) for line in in_file]
    except OSError:
        print(f"Не удалось открыть файл {in_name}")
        return
    out_name = read_file_name("Новый файл", "filtered.txt")
    if out_name is None:
        return
    while True:
        keyword = read_line("Ключевое слово: ")
        if keyword is None:
            return
        keyword = trim(keyword)
        if keyword:
            break
        print("Ошибка: ключевое слово не может быть пустым")

    try:
        out_file = open(out_name, "w", encoding="utf-8")
    except OSError:
        print(f"Не удалось создать файл {out_name}")
        return
    found = 0
    print()
    print(f'Строки со словом "{keyword}":')
    with out_file:
        for number, line in enumerate(lines, start=1):
            if keyword in line:
                out_file.write(line + "\n")
                found += 1
                print(f"{number:>4}: {line}")
    print(f"Просмотрено строк: {len(lines)}, записано в {out_name}: {found}")

if __name__ == "__main__":
    task_09()
