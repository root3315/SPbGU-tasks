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


def read_text_or(prompt, default):
    """Строка; пустой ввод — текст по умолчанию; None — ввод закрыт."""
    text = read_line(f"{prompt} (Enter — {default}): ")
    if text is None:
        return None
    return trim(text) or default


class Lazy:
    """Ленивая задача: сопрограмма async def не выполняется, пока не вызван get()
    или пока её не ждут через await. Результат и исключение сохраняются."""

    def __init__(self, coroutine):
        self.coroutine = coroutine
        self.started = False
        self.done = False
        self.result = None
        self.error = None

    def get(self):
        if not self.started:
            self.started = True
            try:
                self.coroutine.send(None)
            except StopIteration as stop:
                self.result = stop.value
            except Exception as error:
                self.error = error
            else:
                raise RuntimeError("задача ещё выполняется")
            self.done = True
        return self._value()

    def __await__(self):
        if not self.started:
            self.started = True
            try:
                self.result = yield from self.coroutine.__await__()
            except Exception as error:
                self.error = error
            self.done = True
        return self._value()

    def _value(self):
        if self.error is not None:
            raise self.error
        return self.result

    def __del__(self):
        self.coroutine.close()  # незапущенная сопрограмма закрывается без предупреждения


async def make_greeting(name):
    print("  [сопрограмма] начала работу")
    text = f"Привет, {name}!"
    print("  [сопрограмма] результат готов")
    return text


async def sum_range(start, end):
    print("  [сопрограмма] считаю сумму")
    return sum(range(start, end + 1))


def task_06():
    name = read_text_or("Имя", "Мир")
    if name is None:
        return

    print()
    print("1. Вызов make_greeting: сопрограмма создана, но не запущена")
    greeting = Lazy(make_greeting(name))
    print(f"   started = {str(greeting.started).lower()}")

    print("2. Первый get() запускает сопрограмму")
    first = greeting.get()
    print(f"   результат: {first}, started = {str(greeting.started).lower()}")

    print("3. Повторный get(): сопрограмма уже завершена, значение сохранено")
    print(f"   результат: {greeting.get()}")

    print("4. Задача, к которой не обратились, не выполняется вовсе")
    unused = Lazy(sum_range(1, 100))
    print(f"   started = {str(unused.started).lower()}")


if __name__ == "__main__":
    task_06()
