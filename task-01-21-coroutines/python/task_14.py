import threading
import time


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


class SleepFor:
    """Объект ожидания: фоновый поток будит сопрограмму через ms миллисекунд."""

    def __init__(self, ms):
        self.ms = ms

    def __await__(self):
        if self.ms > 0:
            yield self

    def suspend(self, job):
        def wake():
            time.sleep(self.ms / 1000)
            job.resume()
        start_background(wake)


def rounded_elapsed(start):
    """Миллисекунды с момента start, округлённые до 100: таймеры ОС неточны на несколько мс."""
    ms = int((time.monotonic() - start) * 1000)
    return (ms + 50) // 100 * 100


class WhenAll:
    """await WhenAll(tasks): сопрограмма спит, пока не завершатся все задачи группы."""

    def __init__(self, tasks):
        self.tasks = tasks
        self.remaining = len(tasks)
        self.lock = threading.Lock()

    def __await__(self):
        if self.tasks:
            yield self
        return [task.get() for task in self.tasks]

    def suspend(self, parent):
        def child_done(_):
            with self.lock:
                self.remaining -= 1
                last = self.remaining == 0
            if last:
                parent.resume()  # последняя завершившаяся задача будит родителя
        for task in self.tasks:
            Job(self.await_task(task), on_done=child_done)

    @staticmethod
    async def await_task(task):
        try:
            await task
        except Exception:
            pass  # исключение сохранено в задаче, get() пробросит его


async def download(name, ms, size):
    print(f"  {name}: старт, займёт {ms} мс")
    await SleepFor(ms)
    print(f"  {name}: готово")
    return size


async def download_all():
    start = time.monotonic()
    tasks = [Lazy(download("A", 300, 120)), Lazy(download("B", 100, 40)), Lazy(download("C", 200, 75))]
    print("Запускаем три задачи и ждём все")
    sizes = await WhenAll(tasks)
    print(f"Все задачи завершены за ≈ {rounded_elapsed(start)} мс (по очереди было бы 600 мс)")
    print(f"Результаты: A = {sizes[0]}, B = {sizes[1]}, C = {sizes[2]}, сумма {sum(sizes)}")


def task_14():
    Job(download_all()).wait()


if __name__ == "__main__":
    task_14()
