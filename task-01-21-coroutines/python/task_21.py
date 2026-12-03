import heapq
import threading
import time
from collections import deque


def rounded_elapsed(start):
    """Миллисекунды с момента start, округлённые до 100: таймеры ОС неточны на несколько мс."""
    ms = int((time.monotonic() - start) * 1000)
    return (ms + 50) // 100 * 100


class EventLoop:
    """Событийный цикл: очередь готовых сопрограмм, таймеры и неблокирующий ввод-вывод."""

    def __init__(self):
        self.ready = deque()
        self.timers = []  # куча (время пробуждения, номер, сопрограмма)
        self.io_watchers = []
        self.timer_id = 0

    def schedule(self, coroutine, value=None):
        self.ready.append((coroutine, value))

    def schedule_after(self, ms, coroutine):
        heapq.heappush(self.timers, (time.monotonic() + ms / 1000, self.timer_id, coroutine))
        self.timer_id += 1

    def watch_io(self, is_ready, coroutine):
        self.io_watchers.append((is_ready, coroutine))

    def run(self):
        while self.ready or self.timers or self.io_watchers:
            self.run_ready()
            self.wake_timers()
            self.poll_io()
            self.idle_if_nothing_ready()

    def run_ready(self):
        """1. Выполняем сопрограммы, готовые в этом обороте."""
        for _ in range(len(self.ready)):
            coroutine, value = self.ready.popleft()
            try:
                awaitable = coroutine.send(value)
            except StopIteration:
                continue
            awaitable.register(self, coroutine)

    def wake_timers(self):
        """2. Сработавшие таймеры переводим в очередь готовых."""
        now = time.monotonic()
        while self.timers and self.timers[0][0] <= now:
            self.schedule(heapq.heappop(self.timers)[2])

    def poll_io(self):
        """3. Опрашиваем источники ввода-вывода."""
        waiting = []
        for is_ready, coroutine in self.io_watchers:
            if is_ready():
                self.schedule(coroutine)
            else:
                waiting.append((is_ready, coroutine))
        self.io_watchers = waiting

    def idle_if_nothing_ready(self):
        """4. Если делать нечего, спим до ближайшего таймера, но не дольше 5 мс."""
        if self.ready:
            return
        pause = 0.005
        if self.timers:
            pause = min(max(self.timers[0][0] - time.monotonic(), 0), pause)
        if pause > 0:
            time.sleep(pause)


class AsyncSleep:
    """Асинхронная пауза: сопрограмма встаёт в таймеры цикла, поток не блокируется."""

    def __init__(self, ms):
        self.ms = ms

    def __await__(self):
        yield self

    def register(self, loop, coroutine):
        loop.schedule_after(self.ms, coroutine)


class YieldNow:
    """Уступить очередь другим готовым задачам."""

    def __await__(self):
        yield self

    def register(self, loop, coroutine):
        loop.schedule(coroutine)


class MockSocket:
    """Имитация неблокирующего сокета: данные «приходят» из фонового потока."""

    def __init__(self):
        self.data_ready = threading.Event()
        self.buffer = ""
        self.sender = None

    def receive_later(self, data, ms):
        def send():
            time.sleep(ms / 1000)
            self.buffer = data
            self.data_ready.set()
        self.sender = threading.Thread(target=send)
        self.sender.start()

    def async_read(self):
        return SocketRead(self)

    def close(self):
        self.sender.join()


class SocketRead:
    def __init__(self, socket):
        self.socket = socket

    def __await__(self):
        if not self.socket.data_ready.is_set():
            yield self
        self.socket.data_ready.clear()
        return self.socket.buffer

    def register(self, loop, coroutine):
        loop.watch_io(self.socket.data_ready.is_set, coroutine)


async def compute_heavy_step(worker_id):
    print(f"[Worker {worker_id}] начало вычислений")
    await AsyncSleep(300)
    print(f"[Worker {worker_id}] промежуточный шаг завершён")
    await YieldNow()
    await AsyncSleep(200)
    return worker_id * 100


async def network_client(socket):
    print("[NetClient] жду ответ сервера (без блокировки)")
    response = await socket.async_read()
    print(f'[NetClient] получены данные: "{response}"')


async def orchestrator():
    print("[Orchestrator] запуск дочерней задачи")
    result = await compute_heavy_step(42)
    print(f"[Orchestrator] результат дочерней задачи: {result}")


async def heartbeat():
    for i in range(1, 4):
        print(f"[Heartbeat] тик {i}")
        await AsyncSleep(200)


def task_21():
    loop = EventLoop()
    socket = MockSocket()
    socket.receive_later("HTTP/1.1 200 OK {status: 'ready'}", 450)

    # Три независимые задачи в одном потоке
    for coroutine in (orchestrator(), network_client(socket), heartbeat()):
        loop.schedule(coroutine)

    print("=== Запуск событийного цикла ===")
    start = time.monotonic()
    loop.run()
    print(f"=== Все задачи завершены за ≈ {rounded_elapsed(start)} мс "
          f"(последовательно было бы ≈ 1550 мс) ===")
    socket.close()


if __name__ == "__main__":
    task_21()
