"""Verify the linked Zero X51 application, optionally against a local ISP dump."""
import re
import struct
import sys
from pathlib import Path

from intelhex import IntelHex


def check_zero(prefix, stock=None):
    image = IntelHex(str(prefix.with_suffix(".hex")))
    symbols = prefix.with_suffix(".map").read_text()

    def address(name):
        return int(re.search(r"C:\s+([0-9A-Fa-f]+)\s+_" + name + r"\s", symbols)[1], 16)

    assert image.minaddr() == 0 and image.maxaddr() < 0x6C00
    assert image.tobinstr(start=address("usb_desc_device") + 8, size=4) == bytes.fromhex("8a251a00")
    isp = bytes.fromhex("0600ff0901a101850519012902150026ff0075089505b102c0")
    assert isp in image.tobinstr(start=address("hid_report_desc_extra"), size=128)
    assert image.tobinstr(start=address("isp_jump"), size=10) == bytes.fromhex("c2af75f0a5745a027f00")
    masks = bytes(1 << (pin % 8) for pin in (*range(1, 19), 23))
    assert image.tobinstr(start=address("kb_col_masks"), size=19) == masks
    # Stock 33EC, transposed, minus keypad C19..22 and non-ANSI switches.
    # 1EAE handles modifiers directly. The stock Fn sentinel B0 becomes MO(1).
    rows = [
        "00 29 3a 3b 3c 3d 00 3e 3f 40 41 42 43 44 45 46 47 48 00",
        "35 1e 1f 20 21 22 23 24 25 26 27 2d 2e 2a 00 49 4a 4b 00",
        "2b 14 1a 08 15 17 1c 18 0c 12 13 2f 30 31 00 4c 4d 4e 00",
        "39 04 16 07 09 0a 0b 0d 0e 0f 33 34 00 28 00 00 00 00 00",
        "e1 1d 1b 06 19 05 11 10 36 37 38 00 e5 00 00 00 52 00 00",
        "e0 e2 00 00 00 2c 00 00 e6 b0 65 00 e4 00 00 50 51 4f e3",
    ]
    expected = list(bytes.fromhex(" ".join(rows)))
    expected[5*19 + 9] = 0x5221
    keys = struct.unpack("<228H", image.tobinstr(start=address("keymaps"), size=456))
    for i, key in enumerate(expected):
        assert keys[i] == key, (divmod(i, 19), keys[i], key)
    active = bytes(i for i, key in enumerate(expected) if key)
    assert len(active) == 87
    if "_lamp_get " in symbols:
        assert active in image.tobinstr()
    for col, code in {7:0xB3, 8:0xB5, 9:0xB1, 10:0xB2, 12:0xAA, 13:0xA9, 14:0xA8}.items():
        assert keys[114 + col] == code, col
    if stock is not None:
        assert len(stock) in (0x7000, 0x8000)
        assert stock[0xD91:0xD97] == bytes.fromhex("8a251a006130")
        for i in active:
            row, col = divmod(i, 19)
            physical = col + 1 if col < 18 else 23
            offset = physical * 6 + row
            assert stock[0x347C + offset] == 24*row + physical
            if keys[i] < 0xE0:
                assert stock[0x33EC + offset] == keys[i], (row, col)
        # R6 caches C13 (0x16a) for both right Ctrl and right Shift.
        assert stock[0x1ED9:0x1EE0] == bytes.fromhex("90016ae0fe30e5")
        assert stock[0x1F13:0x1F17] == bytes.fromhex("ee30e407")
        assert stock[0x33EC + 65] == 0xB0
        # Compare the actual linked RTS, FPS and letter masks with the factory lists.
        for i, (start, count) in enumerate(((0x4B10, 17), (0x4B21, 9), (0x4B2A, 26))):
            mask = bytearray(19)
            for led in stock[start:start + count]:
                row, col = divmod(led, 24)
                assert 1 <= col <= 18 and row < 6
                mask[col - 1] |= 1 << row
            assert image.tobinstr(start=address("zero_presets") + 19*i, size=19) == mask
        print("Zero X51: RTS, FPS and letter masks match stock")
    print("Zero X51: 87 ANSI positions, Fn shortcuts, USB identity and stock ISP entry OK")


if __name__ == "__main__":
    check_zero(Path(sys.argv[1]), Path(sys.argv[2]).read_bytes() if len(sys.argv) > 2 else None)
