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
    def __init__(self, binary, data_directory, width=80, height=24):
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            os.environ["TERM"] = "xterm-256color"
            os.environ["MAGETERM_CELL_ASPECT"] = "2"
            os.environ["XDG_DATA_HOME"] = data_directory
            os.execv(str(binary), [str(binary)])
        fcntl.ioctl(self.fd, termios.TIOCSWINSZ, struct.pack("HHHH", height, width, 0, 0))
        self.data = bytearray()
        self.finished = False

    def wait(self, *needles, timeout=6):
        until = time.monotonic() + timeout
        while time.monotonic() < until:
            ready, _, _ = select.select([self.fd], [], [], 0.05)
            if ready:
                try:
                    chunk = os.read(self.fd, 65536)
                except OSError as error:
                    raise AssertionError(f"Terminal closed before {needles!r}") from error
                self.data.extend(chunk)
                if b"\x1b[6n" in chunk:
                    os.write(self.fd, b"\x1b[1;1R")
                if any(value in self.data for value in needles):
                    return
        raise AssertionError(f"Terminal did not display {needles!r}")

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

    def triangle(self):
        self.data.clear()
        os.write(self.fd, b"\x1b[<0;48;9M\x1b[<32;42;15M\x1b[<32;54;15M"
                          b"\x1b[<32;48;9M\x1b[<0;48;9m")

    def defend(self):
        # The previous run discovered Water, but this run has not earned it.
        self.triangle()
        self.wait(b"Sort indisponible.")
        # Initial compact layout at 80x24, cell aspect 2. One click per enemy.
        for index, target in enumerate([(40, 9), (48, 13), (40, 17), (32, 13)]):
            self.data.clear()
            self.click(*target)
            self.wait(f"Ennemis : {3 - index}".encode())
        self.wait(b"Vague : 2 | Ennemis : 5", timeout=10)

        # Wave two survives one hit. An empty click repeats the selected attack.
        self.data.clear()
        self.click(43, 9)
        self.wait(b"5/25 PV")
        self.data.clear()
        self.click(37, 8)
        self.wait(b"Vague : 2 | Ennemis : 4")
        # The killing blow announces the 5 PV actually removed, like the arena number.
        self.wait(b"Sort de base : -5 PV sur la cible.")

        self.triangle()
        self.wait(b"Soutien Eau : 1 monstre(s) gele(s), 1 touche(s).")

        line = b"\x1b[<0;33;13M\x1b[<32;45;13M"
        release = b"\x1b[<0;45;13m"
        self.data.clear()
        os.write(self.fd, line + b"\x1b[<2;45;13M\x1b[<2;45;13m" + release)
        self.wait(b"Geste annule.")
        self.data.clear()
        os.write(self.fd, line + release)
        self.wait(b"Symbole reconnu")

        # Continue a held stroke over Quit after regaining focus. Its release
        # must do nothing and the next real click must still restart the game.
        self.data.clear()
        os.write(self.fd, line + b"\x1b[O\x1b[I\x1b[<32;24;24M\x1b[<0;24;24m")
        self.wait(b"Geste annule.")
        self.data.clear()
        self.click(5, 24)
        self.wait(b"Vague : 1 | Ennemis : 4")
        self.wait(b"Monolithe : 100/100 PV")

        # A release outside the terminal may never arrive.
        self.data.clear()
        os.write(self.fd, line + b"\x1b[O\x1b[I")
        self.wait(b"Geste annule.")
        self.data.clear()
        self.click(40, 9)
        self.wait(b"Sort de base : -20 PV")

    def lose(self):
        for hp in [70, 38, 8, 0]:
            self.data.clear()
            self.circle()
            # These near-instant circles add a fractional bonus. The HUD
            # truncates health to whole points, even for sub-ms drawings.
            self.wait(f"Monolithe : {hp}/100 PV".encode(),
                      f"Monolithe : {max(0, hp - 1)}/100 PV".encode())
            if hp == 70:
                # The first wave is gone but the monolith still burns.
                self.data.clear()
                self.wait(b"Monolithe : 68/100 PV", b"Monolithe : 67/100 PV")
        self.wait(b"PARTIE TERMINEE")

    def resize_while_stopped(self, width, height):
        # Suspension orders the events: on resume, the 500 ms deadline is due
        # before the render that sees the new size.
        os.kill(self.pid, signal.SIGSTOP)
        os.waitpid(self.pid, os.WUNTRACED)
        fcntl.ioctl(self.fd, termios.TIOCSWINSZ, struct.pack("HHHH", height, width, 0, 0))
        time.sleep(0.6)
        self.data.clear()
        os.kill(self.pid, signal.SIGCONT)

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


def resize(binary, directory):
    """Issue 15: a resize cancels a pending drawing even if the deadline comes first."""
    resized = Session(binary, directory)
    try:
        resized.wait(b"Jouer pour lancer une nouvelle partie.")
        resized.data.clear()
        resized.click(5, 24)
        resized.wait(b"Vague : 1 | Ennemis : 4")
        resized.data.clear()
        resized.circle()
        resized.wait(b"Autre trait possible")
        resized.resize_while_stopped(96, 24)
        resized.wait(b"Geste annule.")
        time.sleep(0.6)
        resized.wait(b"Monolithe : 100/100 PV")
        resized.wait(b"Vague : 1 | Ennemis : 4")
        assert b"Cercle de feu :" not in resized.data
        # Back to the original layout, the same circle casts once.
        fcntl.ioctl(resized.fd, termios.TIOCSWINSZ, struct.pack("HHHH", 24, 80, 0, 0))
        time.sleep(0.3)
        resized.data.clear()
        resized.circle()
        resized.wait(b"Cercle de feu : 5 cibles.")
        resized.wait(b"Vague : 1 | Ennemis : 0")
    finally:
        resized.close()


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
            assert '"water.triangle"' not in saved
            first.lose()
            saved = save.read_text()
            assert saved.count('"water.triangle"') == 1
            first.data.clear()
            first.click(38, 24)
            first.wait(b"GRIMOIRE - 1/3")
            first.wait(b"Progression enregistree.")
            first.data.clear()
            first.click(35, 24)
            first.wait(b"Cercle de feu")
            first.data.clear()
            first.click(35, 24)
            first.wait(b"Soutien Eau")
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
            second.wait(b"Grimoire : 3 sort(s), 0 recette(s).")
            assert save.read_text() == saved
            assert save.stat().st_mtime_ns == modified
            second.data.clear()
            second.click(18, 24)
            second.wait(b"GRIMOIRE - 1/3")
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
            second.defend()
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
            protected.wait(b"GRIMOIRE - 1/3")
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

        resize(binary, directory)

    print("Terminal OK: title, empty/known grimoire, Play, wave transition, water unlock and cast, cancellation, focus drag, fire damage, defeat, mouse navigation, fresh run, protected future save and resize cancellation.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, default=Path(__file__).resolve().parents[1] / "build/debug/MageTerm")
    args = parser.parse_args()
    run(args.binary.resolve())
