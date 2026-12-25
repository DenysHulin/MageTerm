"""Manual POSIX terminal integration test; all save files live in a temporary directory."""

import argparse
import fcntl
import math
import os
import pty
import select
import signal
import struct
import tempfile
import termios
import time
from pathlib import Path


class Session:
    def __init__(self, binary, data_directory):
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            os.environ["TERM"] = "xterm-256color"
            os.environ["MAGETERM_CELL_ASPECT"] = "2"
            os.environ["XDG_DATA_HOME"] = data_directory
            os.execv(str(binary), [str(binary)])
        fcntl.ioctl(self.fd, termios.TIOCSWINSZ, struct.pack("HHHH", 24, 80, 0, 0))
        self.data = bytearray()
        self.finished = False

    def wait(self, needle, timeout=6):
        until = time.monotonic() + timeout
        while time.monotonic() < until:
            ready, _, _ = select.select([self.fd], [], [], 0.05)
            if ready:
                try:
                    chunk = os.read(self.fd, 65536)
                except OSError as error:
                    raise AssertionError(f"Terminal closed before {needle!r}") from error
                self.data.extend(chunk)
                if b"\x1b[6n" in chunk:
                    os.write(self.fd, b"\x1b[1;1R")
                if needle in self.data:
                    return
        raise AssertionError(f"Terminal did not display {needle!r}")

    def click(self, x, y):
        os.write(self.fd, f"\x1b[<0;{x};{y}M\x1b[<0;{x};{y}m".encode())

    def circle(self):
        for i in range(65):
            angle = 2 * math.pi * i / 64
            x = 40 + round(12 * math.cos(angle))
            y = 13 + round(6 * math.sin(angle))
            code = 0 if i == 0 else 32
            os.write(self.fd, f"\x1b[<{code};{x};{y}M".encode())
        os.write(self.fd, f"\x1b[<0;{x};{y}m".encode())

    def lose(self):
        for hp in [80, 60, 40, 20, 0]:
            self.data.clear()
            self.circle()
            self.wait(f"Monolithe : {hp}/100 PV".encode())
        self.wait(b"PARTIE TERMINEE")

    def exit(self):
        until = time.monotonic() + 4
        while time.monotonic() < until:
            pid, status = os.waitpid(self.pid, os.WNOHANG)
            if pid:
                self.finished = True
                assert os.waitstatus_to_exitcode(status) == 0
                return
            ready, _, _ = select.select([self.fd], [], [], 0.05)
            if ready:
                try:
                    os.read(self.fd, 65536)
                except OSError:
                    pass
        raise AssertionError("Mouse Quit did not exit")

    def close(self):
        if not self.finished:
            os.kill(self.pid, signal.SIGKILL)
            os.waitpid(self.pid, 0)
        os.close(self.fd)


def run(binary):
    with tempfile.TemporaryDirectory(prefix="mageterm-terminal-test-") as directory:
        save = Path(directory) / "mageterm/progression.save"
        first = Session(binary, directory)
        try:
            first.wait(b"Jouer pour lancer une nouvelle partie.")
            first.wait(b"Grimoire : 0 sort(s), 0 recette(s).")
            assert not save.exists()
            first.data.clear()
            first.click(18, 24)
            first.wait(b"GRIMOIRE - 0/0")
            first.wait(b"Aucune decouverte")
            assert not save.exists()
            first.data.clear()
            first.click(5, 24)
            first.wait(b"Jouer pour lancer une nouvelle partie.")
            first.data.clear()
            first.click(5, 24)
            first.wait(b"Vague : 1 | Ennemis : 4")
            first.wait(b"Monolithe : 100/100 PV")
            saved = save.read_text()
            assert '"basic"' in saved and '"fire.circle"' in saved
            first.lose()
            first.data.clear()
            first.click(38, 24)
            first.wait(b"GRIMOIRE - 1/2")
            first.wait(b"Progression enregistree.")
            first.data.clear()
            first.click(35, 24)
            first.wait(b"Cercle de feu")
            first.data.clear()
            first.click(5, 24)
            first.wait(b"PARTIE TERMINEE")
            first.click(24, 24)
            first.exit()
        finally:
            first.close()

        modified = save.stat().st_mtime_ns
        second = Session(binary, directory)
        try:
            second.wait(b"Grimoire : 2 sort(s), 0 recette(s).")
            assert save.read_text() == saved
            assert save.stat().st_mtime_ns == modified
            second.data.clear()
            second.click(18, 24)
            second.wait(b"GRIMOIRE - 1/2")
            second.wait(b"Progression enregistree.")
            second.data.clear()
            second.click(35, 24)
            second.wait(b"Cercle de feu")
            second.data.clear()
            second.click(5, 24)
            second.wait(b"Jouer pour lancer une nouvelle partie.")
            second.data.clear()
            second.click(5, 24)
            second.wait(b"Monolithe : 100/100 PV")
            second.wait(b"Vague : 1 | Ennemis : 4")
            second.click(24, 24)
            second.exit()
        finally:
            second.close()

        future = b"MAGETERM_PROGRESS 90\nFUTURE DATA\n"
        save.write_bytes(future)
        protected = Session(binary, directory)
        try:
            protected.wait(b"Progression non enregistree")
            assert save.read_bytes() == future
            protected.data.clear()
            protected.click(18, 24)
            protected.wait(b"Non enregistre : fichier existant conserve.")
            protected.data.clear()
            protected.click(5, 24)
            protected.wait(b"Jouer pour lancer une nouvelle partie.")
            assert save.read_bytes() == future
            protected.data.clear()
            protected.click(5, 24)
            protected.wait(b"Vague : 1 | Ennemis : 4")
            protected.wait(b"Progression non enregistree ; fichier existant conserve.")
            assert save.read_bytes() == future
            protected.lose()
            protected.data.clear()
            protected.click(38, 24)
            protected.wait(b"GRIMOIRE - 1/2")
            protected.wait(b"Sort de base")
            protected.wait(b"Non enregistre : fichier existant conserve.")
            protected.data.clear()
            protected.click(35, 24)
            protected.wait(b"Cercle de feu")
            protected.click(50, 24)
            protected.exit()
            assert save.read_bytes() == future
        finally:
            protected.close()

    print("Terminal OK: title, empty/known grimoire, Play, fire damage, defeat, mouse navigation, fresh run and protected future save.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, default=Path(__file__).resolve().parents[1] / "build/debug/MageTerm")
    args = parser.parse_args()
    run(args.binary.resolve())
