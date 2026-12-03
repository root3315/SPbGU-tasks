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

VOWEL_LETTERS = "аеёиоуыэюяaeiouy"
CONSONANT_LETTERS = "бвгджзйклмнпрстфхцчшщbcdfghjklmnpqrstvwxz"


def to_lower_letter(char):
    if "A" <= char <= "Z" or "А" <= char <= "Я":
        return chr(ord(char) + 32)
    return "ё" if char == "Ё" else char


def task_05():
    text = read_line("Введите строку:\n")
    if text is None:
        return

    words = vowels = consonants = 0
    inside_word = False
    for char in text:
        if char in WHITESPACE:
            inside_word = False
        elif not inside_word:
            inside_word = True
            words += 1

        lower = to_lower_letter(char)
        if lower in VOWEL_LETTERS:
            vowels += 1
        elif lower in CONSONANT_LETTERS:
            consonants += 1

    print()
    print(f"Символов:  {len(text)}")
    print(f"Слов:      {words}")
    print(f"Гласных:   {vowels}")
    print(f"Согласных: {consonants}")

if __name__ == "__main__":
    task_05()
