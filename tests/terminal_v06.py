"""Timed V06 replays on the real POSIX terminal. No human observations inferred."""

import math
import os
import re
import select
import tempfile
import time
from pathlib import Path

from terminal_smoke import Session


BINARY = Path(__file__).resolve().parents[1] / "build/debug/MageTerm"
HEADER = re.compile(rb"Monolithe : (\d+)/100 PV \| Vague : (\d+) \| Ennemis : (\d+)")


def drain_until(session, deadline):
    # Keep FTXUI rendering during slow input, even when the PTY buffer fills.
    while time.monotonic() < deadline:
        ready, _, _ = select.select([session.fd], [], [], max(0, deadline - time.monotonic()))
        if ready:
            chunk = os.read(session.fd, 65536)
            if not chunk:
                raise AssertionError("Terminal closed during drawing")
            if b"\x1b[6n" in chunk:
                os.write(session.fd, b"\x1b[1;1R")
            session.data.extend(chunk)


def stats(session):
    frames = HEADER.findall(session.data)
    assert frames, "No complete HUD frame"
    return tuple(map(int, frames[-1]))


def draw(session, cx, cy, seconds, split):
    start = time.monotonic()
    for i in range(65):
        drain_until(session, start + seconds * i / 64)
        angle = math.tau * i / 64
        x = cx + round(12 * math.cos(angle))
        y = cy + round(6 * math.sin(angle))
        code = 0 if i == 0 or (split and i == 33) else 32
        os.write(session.fd, f"\x1b[<{code};{x};{y}M".encode())
        if i == 64 or (split and i == 32):
            os.write(session.fd, f"\x1b[<0;{x};{y}m".encode())
    return time.monotonic() - start


def clicks(session, width, height):
    cx, cy = width // 2, height // 2 + 1
    dx, dy = (7, 3) if width == 64 else (8, 4)
    session.data.clear()
    os.write(session.fd, f"\x1b[<0;{cx};{cy - dy}M".encode())
    drain_until(session, time.monotonic() + .3)
    session.wait(b"Dessin en cours...")
    assert stats(session) == (100, 1, 4)
    session.data.clear()
    os.write(session.fd, f"\x1b[<2;{cx};{cy - dy}M\x1b[<2;{cx};{cy - dy}m\x1b[<0;{cx};{cy - dy}m".encode())
    session.wait(b"Dessin annule.")
    assert stats(session) == (100, 1, 4)
    targets = [(cx, cy - dy), (cx + dx, cy), (cx, cy + dy), (cx - dx, cy)]
    for index, (x, y) in enumerate(targets):
        session.data.clear()
        session.click(x, y)
        session.wait(f"Ennemis : {3 - index}".encode())
    session.wait(b"Vague : 2 | Ennemis : 5")
    session.data.clear()
    session.click(cx + 3, cy - dy)
    session.wait(b"5/25 PV")
    session.data.clear()
    session.click(cx - 3, cy - 5)
    session.wait(b"Vague : 2 | Ennemis : 4")
    assert stats(session) == (100, 2, 4)


def replay(width, height, seconds, split):
    with tempfile.TemporaryDirectory(prefix="mageterm-v06-") as directory:
        session = Session(BINARY, directory, width, height)
        try:
            session.wait(b"Grimoire : 0 sort(s), 0 recette(s).")
            session.click(5, height)
            session.wait(b"Vague : 1 | Ennemis : 4")
            assert (Path(directory) / "mageterm/progression.save").is_file()
            if seconds == 1 and not split:
                clicks(session, width, height)
                print(f"{width}x{height} hold/cancel + clicks: {stats(session)}", flush=True)
                session.data.clear()
                os.write(session.fd, b"r")
                session.wait(b"Vague : 1 | Ennemis : 4")
            session.data.clear()
            elapsed = draw(session, width // 2, height // 2 + 1, seconds, split)
            session.wait(b"Vague : 1 | Ennemis : 0")
            impact = stats(session)
            if seconds < 14:
                session.wait(b"Vague : 2 | Ennemis : 5")
                end = stats(session)
                assert abs(impact[0] - (70 - 5 * seconds)) <= 1, impact
                assert end == (impact[0] - 6, 2, 5), (impact, end)
            else:
                assert impact == (0, 1, 0), impact
                session.wait(b"PARTIE TERMINEE")
                end = stats(session)
                assert end == (0, 1, 0), end
            print(f"{width}x{height} {elapsed:.3f}s strokes={1 + split} impact={impact} end={end}", flush=True)
            os.write(session.fd, b"q")
            session.exit()
        finally:
            session.close()


if __name__ == "__main__":
    print("HUD tuples give monolith HP, wave number and surviving enemies.")
    for size in [(64, 22), (80, 24)]:
        for duration, split in [(1, False), (1, True), (10, False)]:
            replay(*size, duration, split)
    replay(80, 24, 14.5, False)
