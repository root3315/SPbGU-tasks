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

def is_word_char(char):
    """Латинская буква, цифра, '_' или буква кириллицы."""
    return (char.isascii() and (char.isalnum() or char == "_")) or "Ѐ" <= char <= "ӿ"


def replace_word(line, old, new):
    """Заменяет все вхождения слова целиком; возвращает строку и число замен."""
    replaced = 0
    pos = line.find(old)
    while pos != -1:
        end = pos + len(old)
        before_ok = pos == 0 or not is_word_char(line[pos - 1])
        after_ok = end == len(line) or not is_word_char(line[end])
        if before_ok and after_ok:
            line = line[:pos] + new + line[end:]
            replaced += 1
            pos = line.find(old, pos + len(new))
        else:
            pos = line.find(old, pos + 1)  # это часть другого слова
    return line, replaced


def read_word(prompt):
    while True:
        word = read_line(prompt)
        if word is None:
            return None
        word = trim(word)
        if word:
            return word
        print("Ошибка: слово не может быть пустым")


def task_10():
    in_name = read_file_name("Исходный файл", "text.txt")
    if in_name is None:
        return
    try:
        with open(in_name, encoding="utf-8") as in_file:
            lines = [read_file_line(line) for line in in_file]
    except OSError:
        print(f"Не удалось открыть файл {in_name}")
        return
    out_name = read_file_name("Новый файл", "result.txt")
    if out_name is None:
        return
    old = read_word("Какое слово заменить: ")
    if old is None:
        return
    new = read_word("На что заменить: ")
    if new is None:
        return

    try:
        out_file = open(out_name, "w", encoding="utf-8")
    except OSError:
        print(f"Не удалось создать файл {out_name}")
        return
    total = 0
    with out_file:
        for line in lines:
            line, replaced = replace_word(line, old, new)
            total += replaced
            out_file.write(line + "\n")
    print()
    print(f"Замен: {total}, результат записан в {out_name}")

if __name__ == "__main__":
    task_10()
