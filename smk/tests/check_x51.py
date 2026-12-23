"""Check the linked SDCC image against the X51's stock key records."""
from lamp_reports import check_reports
import re
import struct
import sys
from pathlib import Path
from intelhex import IntelHex

prefix = Path(sys.argv[1])
symbols = prefix.with_suffix(".map").read_text()
image = IntelHex(str(prefix.with_suffix(".hex")))
stock = Path(sys.argv[2]).read_bytes()
if len(stock) == 61440:
    stock = stock[50176:51080]
assert len(stock) == 904

def address(name):
    return int(re.search(r"C:\s+([0-9A-Fa-f]+)\s+_" + name + r"\s", symbols)[1], 16)

def record(index):
    kind, _, high, low = stock[4*index:4*index+4]
    if kind == 2:
        return record(132 + low)
    if kind == 32:
        return 0x5221  # SMK momentary Fn layer
    assert kind in (0, 6)
    return high * 256 + low

base = address("keymaps")
keys = struct.unpack("<108H", image.tobinstr(start=base, size=216))
assert sum(bool(key) for key in keys) == 87
for i, key in enumerate(keys):
    if key:
        row, col = divmod(i, 18)
        original = record(col*6 + row)
        assert original == key, (row, col, original, key)
print("87 ANSI positions match stock, including Fn")

check_reports(image, address("hid_report_desc_extra"))
