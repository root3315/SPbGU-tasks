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


COMMANDS = {"бег": "run", "атака": "attack", "стоп": "stop", "выход": "exit"}
STATE_AFTER = {"run": "Бег", "stop": "Ожидание", "attack": "Атака"}


def character_logic():
    """Персонаж — генератор: между командами он приостановлен на yield,
    а send(команда) возобновляет его. yield отдаёт наружу текущее состояние."""
    state = "Ожидание"
    combo = 0
    while True:
        command = yield state
        if command == "exit":
            print("  персонаж уходит из игры")
            return
        if command not in STATE_AFTER:
            print("  неизвестная команда")
            continue
        if command == "attack" and state == "Ожидание":
            print("  нельзя атаковать с места: сначала бег")
            continue
        new_state = STATE_AFTER[command]
        combo = combo + 1 if new_state == "Атака" else 0
        if new_state == state and new_state != "Атака":
            print(f"  уже в состоянии «{state}»")
        elif new_state == state:
            print(f"  серия атак: {combo}")
        else:
            print(f"  {state} -> {new_state}")
        state = new_state


def task_20():
    print("Команды: бег, атака, стоп, выход")
    hero = character_logic()
    state = next(hero)  # дошёл до первого yield и ждёт команду
    while True:
        line = read_line(f"[{state}] команда: ")
        command = "exit" if line is None else COMMANDS.get(trim(line), "unknown")
        try:
            state = hero.send(command)
        except StopIteration:
            break


if __name__ == "__main__":
    task_20()
