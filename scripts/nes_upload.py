#!/usr/bin/env python3
"""Copy NES games (.nes) to the T-Deck SD card over USB while t-NES is running.

  nes_upload.py [-p /dev/ttyACM0] put FILE...   copy files into /nes/
  nes_upload.py [-p /dev/ttyACM0] ls            list /nes/
  nes_upload.py [-p /dev/ttyACM0] rm NAME...    delete files in /nes/
  nes_upload.py [-p /dev/ttyACM0] shot [FILE.png] screenshot of what the display shows
  nes_upload.py [-p /dev/ttyACM0] key KEY[+KEY...] [MS]  press keys (names or numbers 0-34), e.g. key enter, key d+l 800
  nes_upload.py [-p /dev/ttyACM0] nav up|down|left|right|click  trackball step or click

Needs pyserial (e.g. PlatformIO's Python: ~/.platformio/penv/bin/python).
"""
import argparse, os, struct, sys, time, zlib
import serial


def wait_line(port, prefix="NES:", timeout=10.0):
    end = time.time() + timeout
    buf = b""
    while time.time() < end:
        buf += port.read_until(b"\n", 8192)  # whole line at once (fast), or what came until the port timeout
        if buf.endswith(b"\n"):
            line = buf.decode(errors="replace").strip()
            buf = b""
            if line.startswith(prefix):
                return line[len(prefix):]
    raise TimeoutError("no answer from t-NES (is it running?)")


def put(port, path):
    name = os.path.basename(path)
    data = open(path, "rb").read()
    crc = zlib.crc32(data) & 0xFFFFFFFF
    port.reset_input_buffer()
    port.write(f"NESPUT {len(data)} {crc:08x} {name}\n".encode())
    ans = wait_line(port)
    if ans != "READY":
        raise RuntimeError(f"{name}: {ans}")
    t = time.time()
    for i in range(0, len(data), 4096):
        port.write(data[i:i + 4096])
        if i + 4096 < len(data):
            ans = wait_line(port)
            if not ans.startswith("ACK"):
                raise RuntimeError(f"{name}: {ans}")
    ans = wait_line(port, timeout=30)
    if ans != "OK":
        raise RuntimeError(f"{name}: {ans}")
    print(f"{name}: {len(data)} bytes in {time.time() - t:.1f} s")


def png(path, w, h, rows):
    """rows: lists of RGB565 values -> 8-bit RGB PNG"""
    raw = b"".join(b"\0" + bytes(c for v in r for c in (
        (v >> 11 & 31) * 255 // 31, (v >> 5 & 63) * 255 // 63, (v & 31) * 255 // 31)) for r in rows)
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def drain(port, quiet=0.6):
    """wait until the device sends nothing (e.g. the rest of an aborted screenshot)"""
    end = time.time() + quiet
    while time.time() < end:
        if port.read(4096):
            end = time.time() + quiet


def shot(port, path):
    drain(port)
    port.write(b"NESSHOT\n")
    head = wait_line(port).split()
    if len(head) != 3 or head[0] != "SHOT":
        raise RuntimeError(f"unexpected answer: {' '.join(head)}")
    w, h = int(head[1]), int(head[2])
    rows = []
    while (ans := wait_line(port)) != "END":
        if not ans.startswith("D ") or len(ans) != 2 + 4 * w:
            raise RuntimeError("garbled screenshot line (USB dropped bytes), try again")
        rows.append([int(ans[2 + 4 * i:6 + 4 * i], 16) for i in range(w)])
    if len(rows) != h:
        raise RuntimeError(f"got {len(rows)} of {h} lines, try again")
    png(path, w, h, rows)
    print(f"{path}: {w}x{h}")


# T-Keyboard key numbers (col * 7 + row)
KEYS = {"q": 0, "w": 1, "sym": 2, "a": 3, "alt": 4, "space": 5, "mic": 6, "e": 7, "s": 8, "d": 9, "p": 10,
        "x": 11, "z": 12, "lshift": 13, "r": 14, "g": 15, "t": 16, "rshift": 17, "v": 18, "c": 19, "f": 20,
        "u": 21, "h": 22, "y": 23, "enter": 24, "b": 25, "n": 26, "j": 27, "o": 28, "l": 29, "i": 30,
        "backspace": 31, "$": 32, "m": 33, "k": 34}


def remote(port, line):
    drain(port, 0.1)
    port.write((line + "\n").encode())
    ans = wait_line(port, timeout=5)
    if ans != "OK":
        raise RuntimeError(ans)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-p", "--port", default=None)
    ap.add_argument("cmd", choices=["put", "ls", "rm", "shot", "key", "nav"])
    ap.add_argument("files", nargs="*")
    a = ap.parse_args()
    if a.port is None:
        import glob
        a.port = (sorted(glob.glob("/dev/ttyACM*")) or ["/dev/ttyACM0"])[0]
    # default DTR/RTS handling: changing them on open resets the ESP32-S3
    port = serial.Serial(a.port, 115200, timeout=0.5)
    if a.cmd == "key":
        if not a.files:
            sys.exit("key: which key?")
        nums = [str(KEYS[k.lower()]) if k.lower() in KEYS else k for k in a.files[0].split("+")]
        ms = a.files[1] if len(a.files) > 1 else "100"
        remote(port, f"NESKEY {','.join(nums)} {ms}")
    elif a.cmd == "nav":
        remote(port, f"NESNAV {a.files[0] if a.files else 'click'}")
    elif a.cmd == "shot":
        for attempt in range(3):  # USB sometimes drops bytes of a long screenshot
            try:
                shot(port, a.files[0] if a.files else "t-nes-shot.png")
                break
            except RuntimeError:
                if attempt == 2:
                    raise
    elif a.cmd == "put":
        for f in a.files:
            put(port, f)
    elif a.cmd == "ls":
        port.reset_input_buffer()
        port.write(b"NESLS\n")
        bad = 0
        while (ans := wait_line(port)) != "END":
            # USB serial sometimes drops bytes: skip lines that do not parse
            parts = ans.split(" ", 2)
            if len(parts) != 3 or parts[0] != "F" or not parts[1].isdigit():
                bad += 1
                continue
            print(f"{int(parts[1]):>8}  {parts[2]}")
        if bad:
            print(f"({bad} garbled line(s) skipped, run ls again for them)",
                  file=sys.stderr)
    else:
        for n in a.files:
            port.reset_input_buffer()
            port.write(f"NESRM {n}\n".encode())
            print(n, wait_line(port))


if __name__ == "__main__":
    try:
        main()
    except (RuntimeError, TimeoutError) as e:
        sys.exit(f"error: {e}")
