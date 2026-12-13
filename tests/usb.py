"""Run the Windows test app with simulated HID interfaces and a hidden Tk window."""
import runpy
import sys
import tkinter as tk
from types import SimpleNamespace
from unittest.mock import patch

reports = [2, 4, 0, 0]


class Device:
    def open_path(self, index):
        self.index = index

    def close(self):
        pass

    def read(self, length):
        return [reports[self.index], 0, 8, 128, 128, 128, 128, 0]

    def set_nonblocking(self, flag):
        pass

    def get_indexed_string(self, index):
        return "letters" if index == 5 else "off"


def devices(*args):
    return [dict(path=i, interface_number=i, release_number=0x210,
                 product_string="PICOSWITCH CONTROLLER") for i in range(4)]


root = tk.Tk()
root.withdraw()
with patch.dict(sys.modules, hid=SimpleNamespace(device=Device, enumerate=devices)), \
     patch.object(tk, "Tk", return_value=root), patch.object(root, "mainloop"):
    app = runpy.run_path("PC-test.pyw")
    assert app["passed"]
    assert app["rows"][0][0]["text"] == "B" and app["rows"][1][0]["text"] == "A"
    reports[:] = [6, 0, 0, 0]
    app["reset"]()
    app["poll"]()
    assert "together" not in app["status"]["text"]
    assert app["indexed"](4) == "off"
    with patch.object(app["messagebox"], "showinfo") as info:
        app["key_dialog"]()
        assert "without a password" in info.call_args.args[1]
root.destroy()
print("PASS simulated HID inputs and rejection of A+B on one device")
