"""Capture STM32 ms,raw,mv frames or replay a saved UART dump."""
import argparse
import csv
from contextlib import nullcontext
import math
import sys


def parse(line):
    text = line.strip()
    if not text or text == "ms,raw,mv":
        return None
    fields = text.split(",")
    if len(fields) != 3 or not all(
            x.isascii() and x.isdecimal() and len(x) <= 10 for x in fields):
        raise ValueError("invalid frame")
    ms, raw, mv = map(int, fields)
    if ms >= 2**32 or raw > 4095 or mv > 65535:
        raise ValueError("out of range")
    return ms, raw, mv


class Summary:
    """Online Welford variance, constant memory even during long runs."""
    def __init__(self):
        self.count = self.bad = self.resets = self.rollovers = 0
        self.mean = self.m2 = 0.0
        self.low, self.high = 65535, 0
        self.previous = None
        self.elapsed = 0

    def add(self, ms, mv):
        if self.previous is not None:
            delta = (ms - self.previous) % 2**32
            if delta >= 2**31:
                self.resets += 1
                self.elapsed = 0
            else:
                if ms < self.previous:
                    self.rollovers += 1
                self.elapsed += delta
        self.previous = ms
        self.count += 1
        d = mv - self.mean
        self.mean += d / self.count
        self.m2 += d * (mv - self.mean)
        self.low, self.high = min(self.low, mv), max(self.high, mv)

    def __str__(self):
        prefix = (f"frames={self.count} skipped={self.bad} "
                  f"rollovers={self.rollovers} resets={self.resets}")
        if not self.count:
            return prefix
        sd = math.sqrt(max(0, self.m2) / self.count)
        return (f"{prefix} min={self.low} max={self.high} "
                f"mean={self.mean:.2f} sd={sd:.2f} mV")


def capture(lines, stream, limit=0):
    stats = Summary()
    writer = csv.writer(stream)
    writer.writerow(["segment", "elapsed_ms", "ms", "raw", "mv"])
    try:
        for line in lines:
            try:
                sample = parse(line)
            except ValueError:
                stats.bad += 1
                continue
            if sample is None:
                continue
            ms, raw, mv = sample
            stats.add(ms, mv)
            writer.writerow([stats.resets, stats.elapsed, ms, raw, mv])
            if stats.count == limit:
                break
    except KeyboardInterrupt:
        pass
    return stats


def read_port(port):
    # Bound each read. Drop the remainder of a truncated frame up to LF.
    partial = False
    while True:
        data = port.read_until(b"\n", size=128)
        if not data:
            continue
        complete = data.endswith(b"\n")
        if not partial:
            yield data.decode("ascii", errors="replace") if complete else "truncated"
        partial = not complete


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    src = parser.add_mutually_exclusive_group(required=True)
    src.add_argument("--input", help="text dump or '-' for stdin")
    src.add_argument("--port", help="serial port, e.g. COM5 or /dev/ttyACM0")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--limit", type=int, default=0, help="number of valid frames, 0 unlimited")
    parser.add_argument("--output", required=True, help="new CSV path, never overwritten")
    args = parser.parse_args()
    if args.limit < 0 or args.baud <= 0:
        parser.error("invalid limit or baud rate")
    try:
        if args.port:
            try:
                import serial
            except ImportError:
                parser.error("live capture requires pip install pyserial")
            source = serial.Serial(args.port, args.baud, timeout=1)
        else:
            source = (nullcontext(sys.stdin) if args.input == "-" else
                      open(args.input, encoding="utf-8-sig", errors="replace"))
        with source as inp, open(args.output, "x", newline="", encoding="utf-8") as out:
            stats = capture(read_port(inp) if args.port else inp, out, args.limit)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(stats)
    return 0 if stats.count else 1


if __name__ == "__main__":
    sys.exit(main())
