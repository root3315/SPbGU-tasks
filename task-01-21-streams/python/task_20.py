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

def check_octet(octet):
    """Причина ошибки или None, если октет верный."""
    if not 1 <= len(octet) <= 3:
        return f'часть "{octet}" должна содержать от 1 до 3 цифр'
    if not all("0" <= char <= "9" for char in octet):
        return f'часть "{octet}" содержит не цифру'
    if len(octet) > 1 and octet[0] == "0":
        return f'часть "{octet}" начинается с нуля'
    if int(octet) > 255:
        return f"часть {octet} больше 255"
    return None


def check_ip(ip):
    if ip.count(".") != 3:
        return "нужно 4 числа через точку"
    for octet in ip.split("."):
        reason = check_octet(octet)
        if reason:
            return reason
    return None


def print_ip_check(ip):
    reason = check_ip(ip)
    print(f"{ip:<18}" + ("корректный" if reason is None else f"ошибка: {reason}"))


def task_20():
    print("Примеры:")
    for ip in ["192.168.1.1", "0.0.0.0", "255.255.255.255", "256.1.1.1",
               "192.168.1", "192.168.01.1", "10.0.0.a", "1.2.3.4."]:
        print_ip_check(ip)

    print()
    print("Свои адреса, пустая строка — конец")
    while True:
        line = read_line("> ")
        if line is None or not trim(line):
            break
        print_ip_check(trim(line))

if __name__ == "__main__":
    task_20()
