#!/usr/bin/env python3
"""Plays the demo through a real pseudo-terminal and checks the POSIX backend.

Sends arrow keys (as escape sequences) and 'q', then verifies that the game drew
the room, moved the player, quit with status 0, and gave the terminal back in
cooked mode (ECHO and ICANON on). Also checks that SIGINT restores the terminal.
Linux and macOS only.

usage: tools/pty_smoke.py path/to/asciiforge_demo
"""

import os
import pty
import select
import signal
import sys
import termios
import time


def read_for(fd, seconds):
    out = b""
    end = time.time() + seconds
    while time.time() < end:
        r, _, _ = select.select([fd], [], [], 0.05)
        if r:
            try:
                chunk = os.read(fd, 65536)
            except OSError:
                break
            if not chunk:
                break
            out += chunk
    return out


def run(demo, finish):
    pid, fd = pty.fork()
    if pid == 0:
        os.execv(demo, [demo])
    out = read_for(fd, 1.0)
    for seq in [b"\x1b[C"] * 3 + [b"\x1bOB", b"d"]:
        os.write(fd, seq)
        out += read_for(fd, 0.15)
    finish(pid, fd)
    out += read_for(fd, 1.0)
    _, status = os.waitpid(pid, 0)
    attrs = termios.tcgetattr(fd)
    os.close(fd)
    return out, status, attrs


def check(name, cond):
    print(("ok   " if cond else "FAIL ") + name)
    return cond


def main():
    demo = os.path.abspath(sys.argv[1])
    good = True

    out, status, attrs = run(demo, lambda pid, fd: os.write(fd, b"q"))
    lflag = attrs[3]
    good &= check("draws the room", b"########" in out)
    good &= check("enters the alternate screen", b"\x1b[?1049h" in out)
    good &= check("moves the player to (5,2)", b"ended at (5,2)" in out)
    good &= check("exits with status 0 on q", os.WIFEXITED(status) and os.WEXITSTATUS(status) == 0)
    good &= check("restores ECHO and ICANON", bool(lflag & termios.ECHO) and bool(lflag & termios.ICANON))
    good &= check("leaves the alternate screen", b"\x1b[?1049l" in out)

    out, status, attrs = run(demo, lambda pid, fd: os.kill(pid, signal.SIGINT))
    lflag = attrs[3]
    good &= check("SIGINT terminates the demo", os.WIFSIGNALED(status) and os.WTERMSIG(status) == signal.SIGINT)
    good &= check("SIGINT restores ECHO and ICANON", bool(lflag & termios.ECHO) and bool(lflag & termios.ICANON))
    sys.exit(0 if good else 1)


if __name__ == "__main__":
    main()
