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


def read_text_or(prompt, default):
    """Строка; пустой ввод — текст по умолчанию; None — ввод закрыт."""
    text = read_line(f"{prompt} (Enter — {default}): ")
    if text is None:
        return None
    return trim(text) or default


background_lock = threading.Lock()
background_threads = []


def start_background(work):
    """Фоновый поток, который разбудит сопрограмму; Job.wait() дождётся всех."""
    thread = threading.Thread(target=work)
    with background_lock:
        background_threads.append(thread)
    thread.start()


def join_background_threads():
    with background_lock:
        threads = background_threads[:]
        background_threads.clear()
    for thread in threads:
        thread.join()


class Job:
    """Сопрограмма, которая стартует сразу. Объект ожидания получает job
    через suspend(job) и сам решает, когда вызвать job.resume()."""

    def __init__(self, coroutine, on_done=None):
        self.coroutine = coroutine
        self.on_done = on_done
        self.finished = threading.Event()
        self.result = None
        self.error = None
        self.resume()

    def resume(self, value=None):
        try:
            awaitable = self.coroutine.send(value)
        except StopIteration as stop:
            self.result = stop.value
            self._finish()
        except Exception as error:
            self.error = error
            self._finish()
        else:
            awaitable.suspend(self)

    def _finish(self):
        self.finished.set()
        if self.on_done:
            self.on_done(self)

    def wait(self):
        self.finished.wait()
        join_background_threads()
        if self.error is not None:
            raise self.error
        return self.result


class AsyncFileReader:
    """await reader.read_block(): блок читается в фоновом потоке, сопрограмма ждёт."""

    def __init__(self, file_name, block_size):
        self.file = open(file_name, "rb")
        self.block_size = block_size

    def read_sync(self):
        """Читает block_size байт и дочитывает хвост символа UTF-8, чтобы не разрезать букву."""
        block = self.file.read(self.block_size)
        while block:
            next_byte = self.file.peek(1)[:1]
            if not next_byte or next_byte[0] & 0xC0 != 0x80:
                break
            block += self.file.read(1)
        return block

    def read_block(self):
        return ReadBlock(self)

    def close(self):
        self.file.close()


class ReadBlock:
    def __init__(self, reader):
        self.reader = reader
        self.block = b""

    def __await__(self):
        yield self
        return self.block

    def suspend(self, job):
        def read():
            self.block = self.reader.read_sync()
            job.resume()
        start_background(read)


def visible(text):
    """Переводы строк и табуляции показываем видимыми символами."""
    return text.replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t")


async def read_file_by_blocks(file_name, block_size):
    try:
        reader = AsyncFileReader(file_name, block_size)
    except OSError:
        print(f"Не удалось открыть файл {file_name}")
        return
    number = total = 0
    while True:
        block = await reader.read_block()
        if not block:
            break
        number += 1
        total += len(block)
        text = block.decode("utf-8", errors="replace")
        print(f"Блок {number} ({len(block)} байт): {visible(text)}")
    reader.close()
    print(f"Прочитано блоков: {number}, байт: {total}")


def task_13():
    file_name = read_text_or("Файл", "poem.txt")
    if file_name is None:
        return
    block_size = read_int_or("Размер блока, байт", 64, 4, 4096)
    if block_size is None:
        return
    print()
    Job(read_file_by_blocks(file_name, block_size)).wait()


if __name__ == "__main__":
    task_13()
