#!/usr/bin/env python3
"""Runs algoviz in a 120 x 36 terminal as a person would: the home screen, a program's code, its
animation, then quit. Fails unless each shows and the app exits with 0.

  python3 .github/smoke.py PATH_TO_ALGOVIZ
"""
import fcntl
import os
import pty
import re
import select
import signal
import struct
import sys
import termios
import time

pid, fd = pty.fork()
if pid == 0:
    os.environ['TERM'] = 'xterm-256color'
    os.execvp(sys.argv[1], sys.argv[1:])
fcntl.ioctl(fd, termios.TIOCSWINSZ, struct.pack('HHHH', 36, 120, 0, 0))


def screen(seconds):
    """What the app drew in the next few seconds, escape codes taken out."""
    out = b''
    end = time.time() + seconds
    while time.time() < end:
        if select.select([fd], [], [], 0.1)[0]:
            try:
                out += os.read(fd, 65536)
            except OSError:
                break
    return re.sub(r'\x1b\[[0-9;?>]*[A-Za-z]|\x1bP.*?\x1b\\|\x1b[()][A-Z0-9]|\x1b[=>]|\x00', '',
                  out.decode('utf-8', 'replace'))


def check(what, ok):
    print(('ok    ' if ok else 'FAIL  ') + what)
    if not ok:
        os.kill(pid, signal.SIGKILL)
        sys.exit(1)


check('the home screen draws', 'DSA, step by step' in screen(5))
os.write(fd, b'\r')
screen(1)  # the first library
os.write(fd, b'\r')
screen(2)  # its first program
os.write(fd, b'\t')
check('a program shows its C code', '#include' in screen(2))
os.write(fd, b'k')
check('its animation draws', len(screen(3).split()) > 20)
for key in [b'\x1b', b'\x1b', b'\x1b', b'q']:
    os.write(fd, key)
    screen(0.5)
end = time.time() + 10
while time.time() < end:
    done, status = os.waitpid(pid, os.WNOHANG)
    if done:
        check('it quits with 0', os.waitstatus_to_exitcode(status) == 0)
        sys.exit(0)
    screen(0.2)
check('it quits', False)
