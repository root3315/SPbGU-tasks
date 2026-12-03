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

def read_file_name(prompt, default_name):
    """Имя файла; пустой ввод — имя по умолчанию."""
    name = read_line(f"{prompt} (Enter — {default_name}): ")
    if name is None:
        return None
    return trim(name) or default_name

def task_08():
    file_name = read_file_name("Файл", "text.txt")
    if file_name is None:
        return
    try:
        with open(file_name, "rb") as in_file:  # байты как есть, без замены \r\n
            data = in_file.read()
    except OSError:
        print(f"Не удалось открыть файл {file_name}")
        return

    lines = data.count(b"\n")  # как в wc: строка — это перевод строки
    words = len(data.split())
    chars = sum(1 for byte in data if byte & 0xC0 != 0x80)  # байты продолжения UTF-8 не считаем

    print(f"Строк:    {lines}")
    print(f"Слов:     {words}")
    print(f"Символов: {chars}")
    print(f"Байт:     {len(data)}")
    print()
    print(f"Как в wc:{lines:>8}{words:>8}{len(data):>8} {file_name}")

if __name__ == "__main__":
    task_08()
