"""Verify the linked K61 application, optionally against REV_2001 stock."""
import re
import struct
import sys
from pathlib import Path

from intelhex import IntelHex


def check_k61(prefix, stock=None):
    image = IntelHex(str(prefix.with_suffix(".hex")))
    symbols = prefix.with_suffix(".map").read_text()

    def data(name, size, offset=0):
        symbol = re.search(r"C:\s+([0-9A-Fa-f]+)\s+_" + name + r"\s", symbols)
        assert symbol, name
        return image.tobinstr(start=int(symbol[1], 16) + offset, size=size)

    assert image.minaddr() == 0 and image.maxaddr() < 0x6C00
    assert data("usb_desc_device", 4, 8) == bytes.fromhex("8a253b01")
    assert data("isp_jump", 10) == bytes.fromhex("c2af75f0a5745a027b00")
    assert bytes.fromhex("0600ff0901a101850519012902150026ff0075089505b102c0") in data("hid_report_desc_extra", 128)
    keys = struct.unpack("<140H", data("keymaps", 280))
    expected = list(bytes.fromhex(
        "29 1e 1f 20 21 22 23 24 25 26 27 2d 2e 2a "
        "2b 14 1a 08 15 17 1c 18 0c 12 13 2f 30 31 "
        "39 04 16 07 09 0a 0b 0d 0e 0f 33 34 00 28 "
        "e1 1d 1b 06 19 05 11 10 36 37 38 00 e5 00 "
        "e0 e3 e2 00 00 2c 00 00 e6 65 e4 00 00 b0"))
    expected[-1] = 0x5221  # MO(1)
    assert list(keys[:70]) == expected
    assert keys[70:83] == (0x35, *range(0x3A, 0x46))
    for row in range(1, 4):
        start = 70 + 14*row + 7
        assert keys[start:start+3] == tuple(range(0x43 + 3*row, 0x46 + 3*row))
    active = bytes(i for i, key in enumerate(expected) if key)
    assert len(active) == 61
    if "_lamp_get " in symbols:
        assert active in image.tobinstr()
    if stock is not None:
        assert len(stock) in (0x7000, 0x8000)
        assert stock[0xF98:0xF9E] == bytes.fromhex("8a253b010120")
        assert stock[0x5735:0x573F] == data("isp_jump", 10)
        assert stock[0x4B35:0x4B47] == bytes.fromhex("758c0575a502758c4575a602758c8575bb02")
        for col in range(14):
            entry = 0x1DA3 + 3*col
            select = int.from_bytes(stock[entry+1:entry+3], "big")
            port, bit = divmod(col + 4, 6)
            assert stock[select+4:select+10] == bytes((0x43, 0xE2+port, 1 << bit,
                                                       0x53, 0x90+8*port, 255 ^ (1 << bit)))
            assert stock[0x474B+col] == 0x50 + 2*col
        for i, key in enumerate(expected):
            row, col = divmod(i, 14)
            index = col * 6 + row + 1
            assert stock[0x46CD + index] == (row+1)*21 + col
            kind, mods, first, last = stock[0x6A00+4*index:0x6A04+4*index]
            assert not kind and not first
            if (row, col) in ((2, 12), (3, 13)):
                assert last == (0x32 if row == 2 else 0x64) and not key
                continue
            usage = 0xDF + mods.bit_length() if mods else last
            assert key == (0x5221 if usage == 0xB0 else usage), (row, col)
    print("K61: 61 ANSI keys, Fn, USB, stock ISP and flash bounds OK")


if __name__ == "__main__":
    check_k61(Path(sys.argv[1]), Path(sys.argv[2]).read_bytes() if len(sys.argv) > 2 else None)
