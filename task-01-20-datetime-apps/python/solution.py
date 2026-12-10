from datetime import date, datetime, timedelta

LINE = "=" * 56
SECONDS_IN_DAY = 24 * 60 * 60
MS_IN_DAY = SECONDS_IN_DAY * 1000
NOW_YEARS = (1900, 2100)  # допустимые годы для расчётов от текущего момента
MONTHS = ["Январь", "Февраль", "Март", "Апрель", "Май", "Июнь",
          "Июль", "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"]
WEEKDAYS = ["Понедельник", "Вторник", "Среда", "Четверг", "Пятница", "Суббота", "Воскресенье"]


def print_title(title):
    print(LINE)
    print(title)
    print(LINE)


def now():
    return datetime.now().replace(microsecond=0)


def read_text(prompt):
    return input(prompt).strip(" \t\r\n")


def is_number(text):
    return 0 < len(text) <= 9 and all("0" <= char <= "9" for char in text)


def parse_parts(text, separator, count):
    """Делит строку на count целых неотрицательных чисел; None, если не получилось."""
    parts = text.split(separator)
    if len(parts) != count or not all(is_number(part) for part in parts):
        return None
    return [int(part) for part in parts]


def is_leap(year):
    return (year % 4 == 0 and year % 100 != 0) or year % 400 == 0


def days_in_month(year, month):
    days = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]
    return 29 if month == 2 and is_leap(year) else days[month - 1]


def make_date(year, month, day, min_year=1, max_year=9999):
    """Дата из чисел; None, если такой даты нет."""
    if not min_year <= year <= max_year or not 1 <= month <= 12:
        return None
    if not 1 <= day <= days_in_month(year, month):
        return None
    return date(year, month, day)


def parse_date(text, min_year=1, max_year=9999):
    parts = parse_parts(text, ".", 3)
    if parts is None:
        return None
    day, month, year = parts
    return make_date(year, month, day, min_year, max_year)


def parse_time(text, with_seconds):
    """Секунды от начала суток для ЧЧ:ММ:СС (или ЧЧ:ММ); None, если время неверное."""
    parts = parse_parts(text, ":", 3 if with_seconds else 2)
    if parts is None:
        return None
    hours, minutes = parts[0], parts[1]
    seconds = parts[2] if with_seconds else 0
    if hours > 23 or minutes > 59 or seconds > 59:
        return None
    return hours * 3600 + minutes * 60 + seconds


def parse_time_ms(text):
    """Миллисекунды от начала суток для ЧЧ:ММ:СС.ммм; None, если время неверное."""
    parts = text.split(".")
    if len(parts) != 2 or len(parts[1]) != 3 or not is_number(parts[1]):
        return None
    seconds = parse_time(parts[0], True)
    if seconds is None:
        return None
    return seconds * 1000 + int(parts[1])


def parse_datetime(text, with_seconds, min_year, max_year):
    parts = text.split()
    if len(parts) != 2:
        return None
    day = parse_date(parts[0], min_year, max_year)
    seconds = parse_time(parts[1], with_seconds)
    if day is None or seconds is None:
        return None
    return make_datetime(day, seconds)


def read_int(prompt, low, high):
    text = read_text(prompt)
    if not is_number(text) or not low <= int(text) <= high:
        print(f"Ошибка! Нужно целое число от {low} до {high}")
        return None
    return int(text)


def read_date(prompt, min_year=1, max_year=9999):
    value = parse_date(read_text(prompt), min_year, max_year)
    if value is None:
        print(f"Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от {min_year} до {max_year}")
    return value


def read_time(prompt, with_seconds):
    value = parse_time(read_text(prompt), with_seconds)
    if value is None:
        print("Ошибка! Нужно время в виде " + ("ЧЧ:ММ:СС" if with_seconds else "ЧЧ:ММ"))
    return value


def read_time_ms(prompt):
    value = parse_time_ms(read_text(prompt))
    if value is None:
        print("Ошибка! Нужно время в виде ЧЧ:ММ:СС.ммм")
    return value


def read_datetime(prompt, with_seconds, min_year, max_year):
    value = parse_datetime(read_text(prompt), with_seconds, min_year, max_year)
    if value is None:
        form = "ДД.ММ.ГГГГ ЧЧ:ММ:СС" if with_seconds else "ДД.ММ.ГГГГ ЧЧ:ММ"
        print(f"Ошибка! Нужны дата и время в виде {form}, год от {min_year} до {max_year}")
    return value


def make_datetime(day, seconds):
    return datetime(day.year, day.month, day.day) + timedelta(seconds=seconds)


def seconds_of_day(moment):
    return moment.hour * 3600 + moment.minute * 60 + moment.second


def seconds_between(start, end):
    return int((end - start).total_seconds())


def day_of_year(day):
    """Сколько дней прошло от 1 января до даты: у 1 января — 0."""
    return (day - date(day.year, 1, 1)).days


def add_months(moment, months):
    """Сдвиг на months месяцев; 31-е число в коротком месяце становится последним днём."""
    index = moment.year * 12 + moment.month - 1 + months
    year, month = index // 12, index % 12 + 1
    return moment.replace(year=year, month=month, day=min(moment.day, days_in_month(year, month)))


def full_months_between(start, end):
    """Число полных месяцев от start до end (start не позже end)."""
    months = (end.year - start.year) * 12 + end.month - start.month
    if add_months(start, months) > end:
        months -= 1
    return months


def format_date(day):
    return f"{day.day:02}.{day.month:02}.{day.year:04}"


def format_time(seconds):
    return f"{seconds // 3600:02}:{seconds % 3600 // 60:02}:{seconds % 60:02}"


def format_hm(seconds):
    return f"{seconds // 3600:02}:{seconds % 3600 // 60:02}"


def format_time_ms(ms):
    return f"{format_time(ms // 1000)}.{ms % 1000:03}"


def format_datetime(moment):
    return f"{format_date(moment.date())} {format_time(seconds_of_day(moment))}"


def format_datetime_ms(moment):
    ms = seconds_of_day(moment) * 1000 + moment.microsecond // 1000
    return f"{format_date(moment.date())} {format_time_ms(ms)}"


def format_12_hour(seconds, am, pm):
    """ЧЧ:ММ по 12-часовой шкале: 00:30 -> 12:30 am, 12:05 -> 12:05 pm."""
    hours, minutes = seconds // 3600, seconds % 3600 // 60
    suffix = am if hours < 12 else pm
    return f"{(hours + 11) % 12 + 1}:{minutes:02}{suffix}"


def compare_times(variant):
    print_title(f"Вариант {variant}. Задача 1: более раннее время суток")
    first = read_time("Первое время (ЧЧ:ММ): ", False)
    if first is None:
        return
    second = read_time("Второе время (ЧЧ:ММ): ", False)
    if second is None:
        return

    if first < second:
        print(f"Раньше первое время: {format_hm(first)}")
    elif second < first:
        print(f"Раньше второе время: {format_hm(second)}")
    else:
        print(f"Значения совпадают: {format_hm(first)}")


def next_inspection(variant):
    print_title(f"Вариант {variant}. Задача 2: следующий осмотр лифта")
    last = read_date("Дата последней профилактики (ДД.ММ.ГГГГ): ", *NOW_YEARS)
    if last is None:
        return
    period = read_int("Периодичность, мес.: ", 1, 120)
    if period is None:
        return

    following = add_months(last, period)
    print(f"Следующий осмотр: {format_date(following)}, {WEEKDAYS[following.weekday()]}")


# Вариант 1
def task_01_1():
    print_title("Вариант 1. Задача 1: месяцы между двумя датами")
    first = read_date("Первая дата (ДД.ММ.ГГГГ): ")
    if first is None:
        return
    second = read_date("Вторая дата (ДД.ММ.ГГГГ): ")
    if second is None:
        return

    start, end = min(first, second), max(first, second)
    print(f"Полных месяцев между {format_date(start)} и {format_date(end)}: "
          f"{full_months_between(start, end)}")


def task_01_2():
    print_title("Вариант 1. Задача 2: таймер стиральной машины")
    duration = read_int("Длительность стирки, мин: ", 1, 600)
    if duration is None:
        return

    start = now()
    print(f"Пуск: {format_datetime(start)}")
    print(f"Окончание стирки: {format_datetime(start + timedelta(minutes=duration))}")


def task_01():
    task_01_1()
    task_01_2()


# Вариант 2
def task_02_1():
    print_title("Вариант 2. Задача 1: дата из года, месяца и дня")
    year = read_int("Год: ", 1, 9999)
    if year is None:
        return
    month = read_int("Месяц: ", 1, 12)
    if month is None:
        return
    day = read_int("День: ", 1, 31)
    if day is None:
        return

    value = make_date(year, month, day)
    if value is None:
        print(f"Ошибка! В месяце {month} года {year} только {days_in_month(year, month)} дн.")
        return
    print(f"Дата: {format_date(value)}, {WEEKDAYS[value.weekday()]}")


def task_02_2():
    print_title("Вариант 2. Задача 2: время работы программы")
    start = datetime.now()
    input("Программа работает. Нажмите Enter, чтобы закрыть её...")
    end = datetime.now()

    print(f"Начало работы:    {format_datetime_ms(start)}")
    print(f"Окончание работы: {format_datetime_ms(end)}")
    print(f"Длительность работы: {(end - start) // timedelta(milliseconds=1)} мс")


def task_02():
    task_02_1()
    task_02_2()


# Вариант 3
def task_03_1():
    print_title("Вариант 3. Задача 1: дата с названием месяца")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"Результат: {value.day:02} {MONTHS[value.month - 1]} {value.year % 100:02}")


def task_03_2():
    print_title("Вариант 3. Задача 2: отчётный квартал")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"Квартал: {(value.month - 1) // 3 + 1}")
    print(f"Прошло дней от начала года: {day_of_year(value)}")


def task_03():
    task_03_1()
    task_03_2()


# Вариант 4
def task_04_1():
    print_title("Вариант 4. Задача 1: дни между двумя датами")
    first = read_date("Первая дата (ДД.ММ.ГГГГ): ")
    if first is None:
        return
    second = read_date("Вторая дата (ДД.ММ.ГГГГ): ")
    if second is None:
        return
    print(f"Дней между датами: {abs((second - first).days)}")


def task_04_2():
    print_title("Вариант 4. Задача 2: трамвай на маршруте")
    departure = read_time("Выход на маршрут (ЧЧ:ММ): ", False)
    if departure is None:
        return
    arrival = read_time("Возврат в депо (ЧЧ:ММ): ", False)
    if arrival is None:
        return

    minutes = (arrival - departure) % SECONDS_IN_DAY // 60  # мог вернуться после полуночи
    print(f"Время на маршруте: {minutes} мин")
    print(f"Целых часов: {minutes // 60}")


def task_04():
    task_04_1()
    task_04_2()


# Вариант 5
def task_05_1():
    print_title("Вариант 5. Задача 1: день, день недели, месяц, год")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"Результат: {value.day} {WEEKDAYS[value.weekday()]} "
          f"{MONTHS[value.month - 1]} {value.year:04}")


def task_05_2():
    print_title("Вариант 5. Задача 2: бег на 3000 м")
    start = read_time("Время старта (ЧЧ:ММ:СС): ", True)
    if start is None:
        return
    finish = read_time("Время финиша (ЧЧ:ММ:СС): ", True)
    if finish is None:
        return

    seconds = (finish - start) % SECONDS_IN_DAY  # забег мог пройти через полночь
    if seconds == 0:
        print("Ошибка! Время финиша совпадает со стартом")
        return
    print(f"Дистанция пройдена за {seconds} с")
    print(f"Средняя скорость: {3000 / seconds:.2f} м/с")


def task_05():
    task_05_1()
    task_05_2()


# Вариант 6
def task_06_1():
    print_title("Вариант 6. Задача 1: часы между двумя значениями времени")
    first = read_time("Первое время (ЧЧ:ММ): ", False)
    if first is None:
        return
    second = read_time("Второе время (ЧЧ:ММ): ", False)
    if second is None:
        return

    minutes = abs(second - first) // 60
    print(f"Между значениями {minutes // 60} ч {minutes % 60} мин")
    print(f"В часах: {minutes / 60:.2f}")


def task_06_2():
    print_title("Вариант 6. Задача 2: название месяца в дате")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"Дата: {value.day} {MONTHS[value.month - 1]} {value.year}")
    print(f"Дней в месяце {MONTHS[value.month - 1]}: {days_in_month(value.year, value.month)}")


def task_06():
    task_06_1()
    task_06_2()


# Вариант 7
def task_07_1():
    print_title("Вариант 7. Задача 1: 12-часовой формат с am/pm")
    value = read_time("Время (ЧЧ:ММ): ", False)
    if value is None:
        return
    print(f"Результат: {format_12_hour(value, ' am', ' pm')}")


def task_07_2():
    print_title("Вариант 7. Задача 2: время до старта корабля")
    launch = read_datetime("Дата и время старта (ДД.ММ.ГГГГ ЧЧ:ММ:СС): ", True, *NOW_YEARS)
    if launch is None:
        return

    current = now()
    print(f"Сейчас: {format_datetime(current)}")
    if launch <= current:
        print("Старт уже состоялся")
        return
    months = full_months_between(current, launch)
    rest = seconds_between(add_months(current, months), launch)
    print("До старта осталось:")
    print(f"  месяцев: {months}")
    print(f"  дней:    {rest // SECONDS_IN_DAY}")
    print(f"  часов:   {rest % SECONDS_IN_DAY // 3600}")
    print(f"  минут:   {rest % 3600 // 60}")
    print(f"  секунд:  {rest % 60}")


def task_07():
    task_07_1()
    task_07_2()


# Вариант 8
def task_08_1():
    print_title("Вариант 8. Задача 1: минуты от начала суток")
    value = read_time("Время (ЧЧ:ММ): ", False)
    if value is None:
        return
    print(f"От начала суток прошло {value // 60} мин")


def task_08_2():
    print_title("Вариант 8. Задача 2: победитель гонки")
    first = read_time_ms("Финиш первого автомобиля (ЧЧ:ММ:СС.ммм): ")
    if first is None:
        return
    second = read_time_ms("Финиш второго автомобиля (ЧЧ:ММ:СС.ммм): ")
    if second is None:
        return

    if first == second:
        print("Автомобили финишировали одновременно")
        return
    winner = 1 if first < second else 2
    print(f"Победил автомобиль {winner}")
    print(f"Разрыв: {abs(second - first)} мс")


def task_08():
    task_08_1()
    task_08_2()


# Вариант 9
def task_09_1():
    print_title("Вариант 9. Задача 1: составляющие времени")
    value = read_time_ms("Время (ЧЧ:ММ:СС.ммм): ")
    if value is None:
        return
    print(f"Часы: {value // 3600000}")
    print(f"Минуты: {value % 3600000 // 60000}")
    print(f"Секунды: {value % 60000 // 1000}")
    print(f"Миллисекунды: {value % 1000}")


def task_09_2():
    print_title("Вариант 9. Задача 2: будильник")
    alarm = read_time("Время сигнала (ЧЧ:ММ): ", False)
    if alarm is None:
        return

    current = now()
    left = (alarm - seconds_of_day(current)) % SECONDS_IN_DAY or SECONDS_IN_DAY
    print(f"Сейчас: {format_time(seconds_of_day(current))}")
    print(f"До сигнала осталось {(left + 59) // 60} мин")  # неполная минута считается целой
    print(f"Сигнал начнётся на {alarm // 60 + 1}-й минуте от начала суток")


def task_09():
    task_09_1()
    task_09_2()


# Вариант 10
def task_10_1():
    print_title("Вариант 10. Задача 1: 12-часовой формат с a/p")
    value = read_time("Время (ЧЧ:ММ): ", False)
    if value is None:
        return
    print(f"Результат: {format_12_hour(value, 'a', 'p')}")


def task_10_2():
    print_title("Вариант 10. Задача 2: микроволновая печь")
    minutes = read_int("Время разогрева, мин: ", 1, 99)
    if minutes is None:
        return

    start = now()
    print(f"Старт: {format_datetime(start)}")
    print(f"Разогрев завершится: {format_datetime(start + timedelta(minutes=minutes))}")


def task_10():
    task_10_1()
    task_10_2()


# Вариант 11
def task_11_1():
    print_title("Вариант 11. Задача 1: дни от начала года")
    value = read_date("Дата (ДД.ММ.ГГГГ): ")
    if value is None:
        return
    print(f"От начала {value.year} года до {format_date(value)} прошло {day_of_year(value)} дн.")


def task_11_2():
    print_title("Вариант 11. Задача 2: визит к доктору")
    visit = read_datetime("Дата и время визита (ДД.ММ.ГГГГ ЧЧ:ММ): ", False, *NOW_YEARS)
    if visit is None:
        return

    current = now()
    print(f"Сейчас: {format_datetime(current)}")
    if visit <= current:
        print("Время визита уже прошло")
        return
    left = seconds_between(current, visit)
    half = "в первой половине дня (до 12:00)" if visit.hour < 12 else "во второй половине дня"
    print(f"До визита осталось {left // 3600} ч {left % 3600 // 60} мин")
    print(f"Визит {half}")


def task_11():
    task_11_1()
    task_11_2()


# Вариант 12
def task_12_1():
    print_title("Вариант 12. Задача 1: миллисекунды между значениями времени")
    first = read_time_ms("Первое время (ЧЧ:ММ:СС.ммм): ")
    if first is None:
        return
    second = read_time_ms("Второе время (ЧЧ:ММ:СС.ммм): ")
    if second is None:
        return
    print(f"Между значениями {abs(second - first)} мс")


def task_12_2():
    print_title("Вариант 12. Задача 2: парламентские каникулы")
    value = read_date("Дата начала каникул (ДД.ММ.ГГГГ): ")
    if value is None:
        return

    passed = day_of_year(value)
    left = (date(value.year, 12, 31) - value).days
    print(f"Полных недель от начала года: {passed // 7}")
    print(f"Дней до конца года: {left}")


def task_12():
    task_12_1()
    task_12_2()


# Вариант 13
def task_13_1():
    print_title("Вариант 13. Задача 1: часы от начала месяца")
    moment = read_datetime("Дата и время (ДД.ММ.ГГГГ ЧЧ:ММ): ", False, 1, 9999)
    if moment is None:
        return
    hours = (moment.day - 1) * 24 + moment.hour
    print(f"От начала месяца прошло полных часов: {hours}")


def task_13_2():
    print_title("Вариант 13. Задача 2: юбилейные даты")
    birth = read_date("Дата рождения (ДД.ММ.ГГГГ): ", *NOW_YEARS)
    if birth is None:
        return

    print("Возраст  Дата        День недели")
    for age in range(5, 101, 5):
        jubilee = add_months(birth, age * 12)
        number = jubilee.isoweekday()
        print(f"{age:>7}  {format_date(jubilee)}  {number} ({WEEKDAYS[number - 1]})")


def task_13():
    task_13_1()
    task_13_2()


# Варианты 14 и 15
def task_14():
    compare_times(14)
    next_inspection(14)


def task_15():
    compare_times(15)
    next_inspection(15)


# Вариант 16
def task_16_2():
    print_title("Вариант 16. Задача 2: продолжительность смены")
    start = read_time("Начало смены (ЧЧ:ММ): ", False)
    if start is None:
        return
    end = read_time("Окончание смены (ЧЧ:ММ): ", False)
    if end is None:
        return

    # смена может перейти через полночь; совпадение времени — смена на сутки
    minutes = ((end - start) % SECONDS_IN_DAY or SECONDS_IN_DAY) // 60
    print(f"Продолжительность смены: {minutes // 60} ч {minutes % 60} мин")


def task_16():
    compare_times(16)
    task_16_2()


# Вариант 17
def task_17_2():
    print_title("Вариант 17. Задача 2: контроль доступа")
    opening = read_time("Начало пропускного режима (ЧЧ:ММ): ", False)
    if opening is None:
        return
    closing = read_time("Окончание пропускного режима (ЧЧ:ММ): ", False)
    if closing is None:
        return
    arrival = read_time("Время прибытия (ЧЧ:ММ): ", False)
    if arrival is None:
        return

    if opening == closing:
        allowed = True  # режим круглосуточный
    elif opening < closing:
        allowed = opening <= arrival <= closing
    else:
        allowed = arrival >= opening or arrival <= closing  # режим через полночь
    print("Вход разрешён" if allowed else "Вход запрещён")


def task_17():
    compare_times(17)
    task_17_2()


# Вариант 18
def task_18_2():
    print_title("Вариант 18. Задача 2: сроки поставки")
    first = read_date("Дата поставки первого поставщика (ДД.ММ.ГГГГ): ")
    if first is None:
        return
    second = read_date("Дата поставки второго поставщика (ДД.ММ.ГГГГ): ")
    if second is None:
        return

    if first == second:
        print(f"Поставки запланированы на один день: {format_date(first)}")
    else:
        supplier = 1 if first < second else 2
        print(f"Раньше поставит поставщик {supplier}: {format_date(min(first, second))}")


def task_18():
    compare_times(18)
    task_18_2()


# Вариант 19
def task_19_2():
    print_title("Вариант 19. Задача 2: техническое обслуживание")
    planned = read_date("Плановая дата ТО (ДД.ММ.ГГГГ): ")
    if planned is None:
        return
    text = read_text("Текущая дата (ДД.ММ.ГГГГ, Enter — сегодня): ")
    current = date.today() if text == "" else parse_date(text)
    if current is None:
        print("Ошибка! Нужна дата в виде ДД.ММ.ГГГГ, год от 1 до 9999")
        return

    days = (planned - current).days
    if days > 0:
        print(f"Срок ещё не наступил: до ТО {days} дн.")
    elif days == 0:
        print("Обслуживание назначено на сегодня")
    else:
        print(f"Срок просрочен на {-days} дн.")


def task_19():
    compare_times(19)
    task_19_2()


# Вариант 20
def task_20_2():
    print_title("Вариант 20. Задача 2: окончание гарантии")
    sale = read_date("Дата продажи (ДД.ММ.ГГГГ): ", *NOW_YEARS)
    if sale is None:
        return
    days = read_int("Гарантийный срок, дн.: ", 1, 3650)
    if days is None:
        return

    expiry = sale + timedelta(days=days)
    print(f"Гарантия истекает: {format_date(expiry)}")


def task_20():
    compare_times(20)
    task_20_2()


TASKS = {
    "1": ("Месяцы между датами, стиральная машина", task_01),
    "2": ("Дата из частей, время работы программы", task_02),
    "3": ("Месяц словом, отчётный квартал", task_03),
    "4": ("Дни между датами, трамвай", task_04),
    "5": ("Дата с днём недели, бег на 3000 м", task_05),
    "6": ("Часы между временами, месяц в тексте", task_06),
    "7": ("Время am/pm, старт корабля", task_07),
    "8": ("Минуты от начала суток, гонка", task_08),
    "9": ("Части времени, будильник", task_09),
    "10": ("Время a/p, микроволновка", task_10),
    "11": ("Дни от начала года, визит к доктору", task_11),
    "12": ("Миллисекунды между временами, каникулы", task_12),
    "13": ("Часы от начала месяца, юбилеи", task_13),
    "14": ("Раннее время, осмотр лифта", task_14),
    "15": ("Раннее время, осмотр лифта", task_15),
    "16": ("Раннее время, рабочая смена", task_16),
    "17": ("Раннее время, пропускной режим", task_17),
    "18": ("Раннее время, сроки поставки", task_18),
    "19": ("Раннее время, техобслуживание", task_19),
    "20": ("Раннее время, гарантийный срок", task_20),
}


def main():
    while True:
        print("\n" + "=" * 50)
        for number, (title, _) in TASKS.items():
            print(f"{number:>2}. {title}")
        print(" 0. Выход")
        print("=" * 50)

        choice = input("Номер варианта -> ").strip()
        if choice == "0":
            break

        print()
        if choice in TASKS:
            TASKS[choice][1]()
        else:
            print("Нет такого варианта")


if __name__ == "__main__":
    try:
        main()
    except EOFError:
        pass  # ввод закрыт: просто завершаем программу
