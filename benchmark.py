"""Compare native gen_step implementations on identical snapshots."""
import ctypes as c
from pathlib import Path
import random
from statistics import median
import sys
import time

N = 5600
State = c.c_float * (592 + 5 * N)


def snapshot(size):
    a = State()
    a[:16] = [.64, -.52, .38, -.3, .61, .46, -.45, .18,
              -.4, .66, .55, -.25, .48, -.4, .51, .28]
    rng = random.Random(451)
    for i in range(592, len(a), 5):
        a[i] = 640 + (rng.random() - .5) * (size or 1280)
        a[i+1] = 360 + (rng.random() - .5) * (size or 720)
    return a


def benchmark(lib):
    step = c.CDLL(str(Path(lib).resolve())).gen_step
    step.argtypes = [c.POINTER(c.c_float), c.c_size_t, c.c_float, c.c_float, c.c_float]
    step.restype = None
    for size in [0, 160, 40, 4]:
        a = snapshot(size)
        times = []
        for _ in range(7):
            b = State.from_buffer_copy(a)
            start = time.perf_counter()
            step(b, len(b), 640, 360, 1)
            times.append((time.perf_counter() - start) * 1000)
            assert b[592] != a[592]
        label = f"{size}x{size}" if size else "1280x720"
        print(f"{lib}  {label}  {median(times):.2f} ms/step")


if __name__ == "__main__":
    for library in sys.argv[1:] or ["dist/genesis_core.dll"]:
        benchmark(library)
