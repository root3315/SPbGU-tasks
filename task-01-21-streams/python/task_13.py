import struct


SURNAME_SIZE = 40
STUDENTS_FILE = "students.dat"
# Та же раскладка байт, что у struct Student в C++:
# char surname[40], int group, 4 байта выравнивания, double avgScore — всего 56 байт
STUDENT_FORMAT = struct.Struct("<40si4xd")

def unpack_student(record):
    data, group, avg_score = STUDENT_FORMAT.unpack(record)
    surname = data.split(b"\0", 1)[0].decode("utf-8", errors="replace")
    return surname, group, avg_score

def print_student_header():
    print(f"{'№':<4}{'Фамилия':<20}{'Группа':>8}{'Балл':>8}")
    print("-" * 40)

def print_student_row(number, record):
    surname, group, avg_score = unpack_student(record)
    print(f"{number:<4}{surname:<20}{group:>8}{avg_score:>8.2f}")

def task_13():
    try:
        in_file = open(STUDENTS_FILE, "rb")
    except OSError:
        print(f"Не удалось открыть файл {STUDENTS_FILE} (сначала запустите задачу 12)")
        return

    print_student_header()
    count = 0
    with in_file:
        while True:
            record = in_file.read(STUDENT_FORMAT.size)  # ровно одна запись
            if len(record) < STUDENT_FORMAT.size:
                break
            count += 1
            print_student_row(count, record)
    if record:
        print(f"В конце файла {len(record)} лишних байт")
    print(f"Прочитано записей: {count}")

if __name__ == "__main__":
    task_13()
