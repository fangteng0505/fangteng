"""Live plotter for single ADC, DMA8 and PID labs. Run without a port for demo."""
import argparse
import csv
import math
import time
from collections import deque
from pathlib import Path

LABELS = {3: ("ADC",), 9: ("PA0", "PA1", "PB0", "PB1", "PC0", "PC1", "PC2", "PC3"),
          4: ("Target", "Speed", "Drive")}
COLORS = ("#54e3c6", "#ffb951", "#94afff", "#ff8089",
          "#e09cff", "#7fcaff", "#def27e", "#f5e8dd")


def decode(line):
    cols = line.strip().split(",")
    if len(cols) not in LABELS or any(not (s.isascii() and s.isdecimal()
                                         and len(s) <= 10) for s in cols):
        raise ValueError("format")
    row = tuple(map(int, cols))
    if row[0] >= 2**32 or max(row[1:]) > 65535:
        raise ValueError("range")
    if (len(row) == 3 and row[1] > 4095) or (len(row) == 4 and max(row[1:]) > 1000):
        raise ValueError("range")
    return row


def demo(t):
    return (t % 2**32,) + tuple(round(1650 + 1120 * math.sin(t / 700 + i * 0.69))
                                for i in range(8))


class Trace:
    def __init__(self):
        self.rows = deque(maxlen=10000)
        self.bad = 0
        self.partial = b""
        self.discard = False

    def feed(self, chunk):
        for part in chunk.splitlines(keepends=True):
            self.partial += part
            if len(self.partial) > 128:
                self.partial = b""
                self.discard = True
            if not part.endswith(b"\n"):
                continue
            line = self.partial.decode("ascii", "replace").strip()
            self.partial = b""
            if self.discard:
                self.discard = False
                self.bad += 1
            elif line and not line.startswith("ms,"):
                try:
                    self.append(decode(line))
                except ValueError:
                    self.bad += 1

    def append(self, row):
        if self.rows:
            prev_t, prev = self.rows[-1]
            delta = (row[0] - prev[0]) % 2**32
            if len(prev) != len(row) or delta >= 2**31:
                self.rows.clear()
        self.rows.append((prev_t + delta if self.rows else 0, row))

    def save(self, path):
        if not self.rows:
            raise ValueError("No frames yet")
        n = len(self.rows[-1][1])
        with Path(path).open("x", newline="", encoding="utf-8") as f:
            writer = csv.writer(f)
            writer.writerow(["ms", "raw", "mv"] if n == 3 else ["ms", *LABELS[n]])
            writer.writerows(row for _, row in self.rows)


def main():
    import tkinter as tk
    from tkinter import filedialog, messagebox

    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--port", help="COM5 or /dev/ttyACM0, 115200 8N1")
    p.add_argument("--self-test", action="store_true", help=argparse.SUPPRESS)
    args = p.parse_args()
    port = None
    if args.port:
        try:
            import serial
            port = serial.Serial(args.port, 115200, timeout=0)
        except (ImportError, OSError) as exc:
            p.error(str(exc))

    root = tk.Tk()
    root.title("STM32G4 Labs   /   Signal monitor")
    root.geometry("1020x560")
    root.minsize(760, 410)
    root.configure(bg="#0e1725")
    trace = Trace()
    frozen = tk.BooleanVar(value=False)
    controls = tk.Frame(root, bg="#0e1725")
    controls.pack(fill="x", padx=22, pady=18)
    status = tk.StringVar(value=args.port or "DEMO  /  Synthetic ADC signals")
    tk.Label(controls, textvariable=status, fg="white", bg="#0e1725",
             font=("Segoe UI", 13, "bold")).pack(side="left")

    def save():
        name = filedialog.asksaveasfilename(defaultextension=".csv", confirmoverwrite=False)
        if name:
            try:
                trace.save(name)
            except (OSError, ValueError) as exc:
                messagebox.showerror("Choose a new file name", str(exc))

    tk.Button(controls, text="Export CSV", command=save).pack(side="right")
    tk.Checkbutton(controls, text="Freeze view", variable=frozen,
                   bg="#0e1725", fg="white", selectcolor="#243752",
                   activebackground="#0e1725", activeforeground="white").pack(side="right", padx=12)
    c = tk.Canvas(root, bg="#101e30", highlightthickness=0)
    c.pack(fill="both", expand=True, padx=20, pady=(0, 20))
    start = time.monotonic()

    def text(x, y, label, color="#aabfd4", anchor="w"):
        c.create_text(x, y, text=label, fill=color, font=("Consolas", 11), anchor=anchor)

    def draw():
        if frozen.get():
            return
        c.delete("all")
        if not trace.rows:
            text(28, 30, f"Waiting for ADC, DMA8 or PID frames   /   skipped {trace.bad}")
            return
        now, latest = trace.rows[-1]
        n = len(latest)
        labels = LABELS[n]
        maximum = 1000 if n == 4 else 3600
        units = "relative" if n == 4 else "mV"
        right, bottom = c.winfo_width() - 188, c.winfo_height() - 54
        if right < 200 or bottom < 100:
            return
        top = 46
        left = 68
        data = []
        for stamp, row in reversed(trace.rows):
            if now - stamp > 10000:
                break
            data.append((stamp, row[2:] if n == 3 else row[1:]))
        maximum = max(maximum, max(max(values) for _, values in data))
        text(left, 21, f"{units}   /   10 s window   /   {len(trace.rows)} buffered   /   {trace.bad} skipped")
        for i in range(6):
            y = top + (bottom-top)*i/5
            x = left + (right-left)*i/5
            c.create_line(left, y, right, y, fill="#293d54")
            c.create_line(x, top, x, bottom, fill="#293d54")
            text(left-9, y, str(round(maximum*(5-i)/5)), anchor="e")
            text(x, bottom+22, f"{2*i-10} s", anchor="center")
        for j, label in enumerate(labels):
            color = COLORS[j]
            text(right+18, top+14+j*29, f"{label:<7} {data[0][1][j]:5d}", color)
            coords = []
            for stamp, values in data:
                coords.extend([right-(now-stamp)*(right-left)/10000,
                               bottom-values[j]*(bottom-top)/maximum])
            if len(coords) >= 4:
                c.create_line(*coords, fill=color, width=2)

    def tick():
        if port:
            try:
                trace.feed(port.read(4096))
            except OSError as exc:
                status.set(f"Disconnected: {exc}")
                return
        else:
            trace.append(demo(round(1000*(time.monotonic()-start))))
        draw()
        root.after(50, tick)

    try:
        if args.self_test:
            for t in range(0, 10001, 50):
                trace.append(demo(t))
            root.update()
            if c.winfo_width() < 400:
                root.wait_visibility(c)
                root.update_idletasks()
            draw()
            assert len(c.find_all()) > 30, (c.winfo_width(), c.winfo_height(), len(c.find_all()))
            print("Scope demo rendered", len(c.find_all()), "canvas items")
            root.destroy()
        else:
            tick()
            root.mainloop()
    finally:
        if port:
            port.close()


if __name__ == "__main__":
    main()
