"""Read PicoSwitch HID reports on Windows. Requires Python 3, Tk and hidapi."""
import re
import time
import tkinter as tk
from tkinter import messagebox

import hid

BG, PANEL, MUTED, GREEN = "#101921", "#1a2934", "#aec3d0", "#62e5ae"
root = tk.Tk()
root.title("PicoSwitch · USB test")
root.configure(bg=BG, padx=22, pady=18)


def label(text, size=11, color="white", parent=root, bold=False):
    return tk.Label(parent, text=text, fg=color, bg=parent["bg"], anchor="w", justify="left",
                    font=("Segoe UI", size, "bold" if bold else "normal"))


label("PicoSwitch   /   Two players", 18, bold=True).pack(fill="x")
sub = label("Looking for PicoSwitch…", 10, MUTED)
sub.pack(fill="x", pady=(0, 12))
label("Pair one at a time. Hold Xbox A on one and Xbox B on the other.").pack(fill="x", pady=(0, 10))
rows = []
for slot in range(4):
    row = tk.Frame(root, bg=PANEL, padx=12, pady=9)
    row.pack(fill="x", pady=3)
    label("USB " + str(slot+1), 12, parent=row, bold=True).pack(side="left")
    key = label("–", 12, MUTED, row, True)
    key.pack(side="left", padx=20)
    count = label("", 10, MUTED, row)
    count.pack(side="right")
    rows.append((key, count))
status = label("", 12, GREEN, bold=True)
status.pack(fill="x", pady=(12, 3))
label("USB reports only. Four interfaces can appear even with no pads connected.\n"
      "For Wi-Fi, hold BOOTSEL for 3 seconds and release. In v2.1 join PicoSwitch Setup.", 10, MUTED).pack(fill="x")
devices, states, last = {}, {}, {}
seen = set()
passed = False
counts = [0]*4
scan = 0
layout = "positions"


def reset():
    global passed
    passed = False
    seen.clear()
    counts[:] = [0]*4


def indexed(index):
    for _, handle, version in devices.values():
        if version >= 0x0200:
            try:
                return handle.get_indexed_string(index)
            except (OSError, ValueError):
                continue
    return ""


def key_dialog():
    key = indexed(4)
    if any(v >= 0x0210 for _, _, v in devices.values()):
        messagebox.showinfo("PicoSwitch Setup",
                            ("Wi-Fi is on." if key == "open" else "Hold BOOTSEL for 3 seconds and release.") +
                            "\nJoin PicoSwitch Setup without a password.\nOpen http://192.168.4.1 on your phone."
                            "\nConfirm your changes with a short BOOTSEL press.")
    elif re.fullmatch("[0-9a-f]{16}", key or ""):
        messagebox.showinfo("PicoSwitch · Private setup key",
                            f"Wi-Fi network    PicoSwitch\nPassword    {key}\n\nOpen http://192.168.4.1 on your phone.")
    else:
        messagebox.showwarning("Setup unavailable",
                               "Connect a v2 PicoSwitch to this PC. Hold BOOTSEL for 3 seconds while powered, "
                               "then release and wait for Wi-Fi to start. Try again.")


bar = tk.Frame(root, bg=BG)
bar.pack(fill="x", pady=(10, 0))
for text, fn in (("Reset test", reset), ("Wi-Fi setup", key_dialog)):
    tk.Button(bar, text=text, command=fn, bg=PANEL, fg="white", relief="flat",
              padx=12, pady=5).pack(side="left", padx=(0, 10))


def drop(i):
    devices.pop(i)[1].close()
    states.pop(i, None)
    last.pop(i, None)
    reset()


def poll():
    global scan, passed, layout
    now = time.monotonic()
    if now >= scan:
        scan = now + 1
        found = {d["interface_number"]: d for d in hid.enumerate(0xf0d, 0x92)
                 if d["product_string"] == "PICOSWITCH CONTROLLER" and 0 <= d["interface_number"] < 4}
        for i in list(devices):
            if i not in found or found[i]["path"] != devices[i][0]:
                drop(i)
        for i, d in found.items():
            if i in devices:
                continue
            h = hid.device()
            try:
                h.open_path(d["path"])
                h.set_nonblocking(1)
            except OSError:
                h.close()
                continue
            devices[i] = (d["path"], h, d["release_number"])
        layout = indexed(5) if any(v >= 0x0200 for _, _, v in devices.values()) else "positions"
        mode = {"positions": "Nintendo positions", "letters": "Xbox letters"}.get(layout, "Switch output names")
        sub.config(text=f"{len(devices)} / 4 USB interfaces open   ·   {mode}")
    keys = ("X A B Y" if layout == "positions" else "Y B A X").split()
    keys += "LB RB LT RT View Menu LS RS Xbox Share".split()
    active = {}
    for i, (key, count) in enumerate(rows):
        if i in devices:
            try:
                for _ in range(64):
                    b = devices[i][1].read(16)
                    if not b:
                        break
                    if len(b) != 8:
                        continue
                    mask = b[0] | (b[1] << 8)
                    if mask & ~states.get(i, 0):
                        counts[i] += 1
                        seen.add(i)
                    states[i] = mask
                    last[i] = now
            except OSError:
                drop(i)
        fresh = i in devices and now-last.get(i, -1) < 0.18
        m = states.get(i, 0) if fresh else 0
        if m:
            active[i] = m
        desc = " + ".join(k for n, k in enumerate(keys) if m & (1 << n))
        key.config(text=desc or ("No buttons held" if fresh else "Waiting for data"), fg=GREEN if m else MUTED)
        count.config(text=f"{counts[i]} presses")
    if any(a == 2 and b == 4 and i != j for i, a in active.items() for j, b in active.items()):
        passed = True
    status.config(text="A and B detected together on separate USB inputs" if passed else
                  f"Button activity on {len(seen)} USB inputs")
    root.after(16, poll)


poll()
root.mainloop()
