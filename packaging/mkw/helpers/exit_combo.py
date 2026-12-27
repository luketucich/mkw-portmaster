#!/usr/bin/env python3
"""Watch the handheld's built-in gamepad for Select+Start or Menu/Mode+Start and send SIGTERM."""
import os
import select
import signal
import struct
import sys

EV_KEY = 1
EVENT = struct.Struct("llHHi")
INPUTS = "/sys/class/input"

# Standard Linux evdev gamepad codes (verified against linux/input-event-codes.h).
# Do NOT include 311 (BTN_TR / R1) or 312 (BTN_TL2 / L2), which caused L2+Start and Select+R1 to exit.
START_CODES = (315,)       # BTN_START
MOD_CODES = (314, 316)     # BTN_SELECT, BTN_MODE (Menu/FN)


def read_text(path: str) -> str:
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            return f.read().strip()
    except OSError:
        return ""


def key_bitmap(event: str) -> list[int]:
    parts = read_text(f"{INPUTS}/{event}/device/capabilities/key").split()
    return [int(w, 16) for w in parts][::-1]


def has_code(words: list[int], code: int) -> bool:
    idx = code // 64
    return idx < len(words) and bool((words[idx] >> (code % 64)) & 1)


def find_devices() -> list[tuple[str, int]]:
    if not os.path.isdir(INPUTS):
        return []
    found = []
    for name in sorted(os.listdir(INPUTS)):
        if not name.startswith("event"):
            continue
        words = key_bitmap(name)
        if not (any(has_code(words, c) for c in START_CODES) and any(has_code(words, c) for c in MOD_CODES)):
            continue
        real = os.path.realpath(f"{INPUTS}/{name}/device")
        if "/virtual/" in real or "/usb" in real or "bluetooth" in real:
            continue
        found.append(f"/dev/input/{name}")
    fds = []
    for path in found:
        try:
            fds.append((path, os.open(path, os.O_RDONLY | os.O_NONBLOCK)))
        except OSError:
            pass
    return fds


def main() -> int:
    if len(sys.argv) != 2:
        return 0
    pid = int(sys.argv[1])
    devs = find_devices()
    if not devs:
        print("exit_combo: no built-in gamepad event device found; use OS hotkey to quit")
        return 0
    fd_to_held = {fd: set() for _, fd in devs}
    fds = [fd for _, fd in devs]
    try:
        while True:
            try:
                os.kill(pid, 0)
            except OSError:
                return 0
            ready, _, _ = select.select(fds, [], [], 1.0)
            for fd in ready:
                try:
                    data = os.read(fd, EVENT.size * 64)
                except OSError:
                    continue
                held = fd_to_held[fd]
                for i in range(0, len(data) - EVENT.size + 1, EVENT.size):
                    _, _, kind, code, value = EVENT.unpack_from(data, i)
                    if kind != EV_KEY:
                        continue
                    if value:
                        held.add(code)
                    else:
                        held.discard(code)
                    if any(s in held for s in START_CODES) and any(m in held for m in MOD_CODES):
                        print("exit_combo: quit hotkey pressed, sending SIGTERM")
                        try:
                            os.kill(pid, signal.SIGTERM)
                        except OSError:
                            pass
                        return 0
    finally:
        for fd in fds:
            try:
                os.close(fd)
            except OSError:
                pass


if __name__ == "__main__":
    raise SystemExit(main())
