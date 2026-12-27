# ZUOYA X51 ? experimental ANSI LampArray build

The ciy-x77 x51 variant uses the SH68F89 board driver. It retains the SMK
keyboard, lock indicators, ISP and multimedia reports. The stock X51 dump
contains USB 258a:0016 and two tables at offsets 50176 and 50704 (matrix
and indirect key records). All 87 populated ANSI base positions match.
The Fn key selects SMK layer 1. This is not a copy of the vendor effects,
macros or all secondary actions. Fn+Left/Right set animation direction;
Fn+F9 cycles SMK effects, PgUp/PgDn adjust brightness, -/= speed, Up/Down
colour. These local settings apply in autonomous mode.

Fn+End toggles Fn Lock for F1-F12 only. When locked, the top row runs its
shortcuts directly (including F9 for lighting and F10/F11/F12 for volume
down/up/mute). Hold Fn for standard F1-F12. Fn Lock starts off at power-up.
End alone works normally. Fn+Windows independently toggles GUI lock, which
blocks Windows and Menu presses. Both locks work in either lighting mode.
Windows and End each blink three times over about 1.5 seconds: red when
locked, green when unlocked. This also works with the backlight off and
does not overwrite the running effect or the host's colours.

Interface 1 adds HID usage page 0x59, usage 1, feature IDs 8?13.
Positions use approximate matrix spacing. SET_REPORT is reassembled on
8-byte EP0. Mode 0 accepts staged multi/range updates, flag 1 publishes;
mode 1 or a USB reset resumes SMK effects. Frames are not saved to EEPROM.

## X51 RGB shortcuts (vendor HID input)

In LampArray host mode (AutonomousMode = 0), each RGB shortcut press sends
one interrupt IN report instead of changing the stored local settings. No
release or auto-repeat is sent. In autonomous mode the keys work locally
without sending reports. Media, GUI lock and ordinary keys are unaffected.
Host mode does not identify the controlling application: Windows Dynamic
Lighting can also enable it. Opening the input collection alone does not.

On USB 258a:0016, interface 1, select the **top-level collection** with
usage page **0xFF51**, usage **0x01** (not ISP or LampArray). Read three
bytes from endpoint 0x82 via HID, allowing for OS padding:
`0E command sequence`. The last byte increments modulo 256 per press;
accept any starting value after connection. Example: `0E 01 07` is next
effect, sequence 7. There is no vendor output or feature report.

| Fn + key (ANSI, Fn Lock off) | Command (hex) | Meaning |
|---|---|---|
| F9 | 01 | Next effect |
| PgUp / PgDn | 02 / 03 | Brightness up / down |
| - / = | 04 / 05 | Speed up / down |
| Up / Down | 06 / 07 | Colour forward / back |
| Left / Right | 08 / 09 | Set direction left / right |
| 1 / 2 / 3 / 4 | 0A / 0B / 0C / 0D | Select effect 0 / 1 / 2 / 3 |
| 5 | 0E | Lights off |
| Delete | 0F | Reset lighting defaults |

Read-only example with Python's `hidapi` package while a host controls lighting:

```python
import hid

info = next(d for d in hid.enumerate(0x258A, 0x0016)
            if (d["usage_page"], d["usage"]) == (0xFF51, 1))
device = hid.device()
device.open_path(info["path"])
try:
    while True:
        data = device.read(64, 500)
        if len(data) >= 3 and data[0] == 0x0E:
            print(f"command={data[1]:02X} sequence={data[2]}")
finally:
    device.close()
```

## Reproduce from repository root

Use the project's Meson prerequisites (tested with SDCC 4.5.0), GCC and
Python intelhex. The last check takes the unmodified 61440-byte X51
application backup, not the raw ISP dump or full flash.

    meson setup build
    meson compile -C build ciy-x77_x51_smk.hex
    gcc -Wall -Wextra -Werror tests/x51.c src/smk/lamp.c -o build/test-x51
    build/test-x51
    python3 tests/check_x51.py build/ciy-x77_x51_smk /path/to/zuoya-x51-firmware.bin

## Hardware validation outstanding

Application only. No bootloader included. The matching key records do not
prove PCB wiring, LED order, USB timing or re-entry into ISP. Before writing,
verify the board revision and recovery path with a hardware programmer.
Check all keys, modifiers, Fn/media, lock LEDs and rollover, then Windows
Dynamic Lighting enumeration, individual corners, solid fill, animation,
typing under load and return to autonomous mode. Do not use the X77 flash
target solely on the basis of the matching USB IDs.
