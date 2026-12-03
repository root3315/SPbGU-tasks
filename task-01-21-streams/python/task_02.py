TABLE_SIZE = 10
TABLE_CELL = 5


def print_table_separator():
    # Аналог setfill('-'): поле заполняется заданным символом
    print(f"{'':{TABLE_CELL}}-+{'':-<{TABLE_SIZE * TABLE_CELL}}")


def task_02():
    print(f"Таблица умножения от 1 до {TABLE_SIZE}")
    print()
    print(f"{'x':>{TABLE_CELL}} |" + "".join(f"{j:>{TABLE_CELL}}" for j in range(1, TABLE_SIZE + 1)))
    print_table_separator()
    for i in range(1, TABLE_SIZE + 1):
        row = "".join(f"{i * j:>{TABLE_CELL}}" for j in range(1, TABLE_SIZE + 1))
        print(f"{i:>{TABLE_CELL}} |{row}")
    print_table_separator()

    print()
    print("Квадраты с ведущими нулями:")
    for i in range(1, TABLE_SIZE + 1):
        print(f"{i:>2} x {i:>2} = {i * i:0>3}")

if __name__ == "__main__":
    task_02()
