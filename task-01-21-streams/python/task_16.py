import os
import struct


INTS_FILE = "numbers.dat"
INT_FORMAT = struct.Struct("<i")  # int в C++ — 4 байта


def create_ints_file():
    with open(INTS_FILE, "wb") as out_file:
        for i in range(1, 11):
            out_file.write(INT_FORMAT.pack(i * 10))


def task_16():
    if not os.path.exists(INTS_FILE):
        print(f"Файла {INTS_FILE} нет, создаётся пример: 10 20 ... 100")
        try:
            create_ints_file()
        except OSError:
            print("Не удалось создать файл")
            return
    try:
        file = open(INTS_FILE, "r+b")
    except OSError:
        print(f"Не удалось открыть файл {INTS_FILE}")
        return

    with file:
        # Размер файла: переходим в конец (seek) и спрашиваем позицию (tell)
        file.seek(0, os.SEEK_END)
        size = file.tell()
        count = size // INT_FORMAT.size
        print(f"Размер файла: {size} байт, чисел: {count}")
        if count == 0:
            return

        reversed_numbers = []
        for i in range(count - 1, -1, -1):
            file.seek(i * INT_FORMAT.size)
            reversed_numbers.append(INT_FORMAT.unpack(file.read(INT_FORMAT.size))[0])
        print("Было:  " + " ".join(str(n) for n in reversed(reversed_numbers)))

        file.seek(0)
        file.write(b"".join(INT_FORMAT.pack(n) for n in reversed_numbers))
        file.flush()

        file.seek(0)
        data = file.read(count * INT_FORMAT.size)
        check = [value for (value,) in INT_FORMAT.iter_unpack(data)]
        print("Стало: " + " ".join(str(n) for n in check))

if __name__ == "__main__":
    task_16()
