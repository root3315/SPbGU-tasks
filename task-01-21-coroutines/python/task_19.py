import re
import threading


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
    text = text.strip(" \t\n\v\f\r")
    if not INT_PATTERN.fullmatch(text):
        return None
    value = int(text)
    return value if INT_MIN <= value <= INT_MAX else None


def read_int_or(prompt, default, min_value, max_value):
    """Целое число из диапазона; пустой ввод — значение по умолчанию; None — ввод закрыт."""
    while True:
        line = read_line(f"{prompt} (Enter — {default}): ")
        if line is None:
            return None
        if not trim(line):
            return default
        value = parse_int(line)
        if value is not None and min_value <= value <= max_value:
            return value
        print(f"Ошибка: нужно целое число от {min_value} до {max_value}")


class StopSource:
    """Аналог std::stop_source: флаг отмены и обработчики (stop_callback)."""

    def __init__(self):
        self.stopped = threading.Event()
        self.callbacks = []

    def stop_requested(self):
        return self.stopped.is_set()

    def add_callback(self, callback):
        self.callbacks.append(callback)

    def request_stop(self):
        self.stopped.set()
        for callback in self.callbacks:
            callback()


def count_until_stopped(token):
    """Генератор проверяет флаг отмены на каждой итерации."""
    i = 1
    while True:
        if token.stop_requested():
            print(f"  генератор: отмена перед числом {i}, выхожу")
            return
        yield i
        i += 1


def task_19():
    limit = read_int_or("После какого числа отменить", 5, 1, 1000)
    if limit is None:
        return
    print()

    source = StopSource()
    reached_limit = threading.Event()
    may_continue = threading.Event()

    def work():
        for value in count_until_stopped(source):
            print(f"  поток: получено {value}")
            if value == limit:
                reached_limit.set()
                may_continue.wait()  # ждём, пока главный поток отменит
        print("  поток: генератор завершился")

    worker = threading.Thread(target=work)
    worker.start()
    source.add_callback(lambda: print("  stop_callback: получен запрос на отмену"))

    reached_limit.wait()
    print("Главный поток: request_stop()")
    source.request_stop()
    may_continue.set()
    worker.join()


if __name__ == "__main__":
    task_19()
