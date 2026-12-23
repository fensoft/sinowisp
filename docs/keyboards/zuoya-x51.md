# ZUOYA X51 ? experimental ANSI LampArray build

The ciy-x77 x51 variant uses the SH68F89 board driver. It retains the SMK
keyboard, lock indicators, ISP and multimedia reports. The stock X51 dump
contains USB 258a:0016 and two tables at offsets 50176 and 50704 (matrix
and indirect key records). All 87 populated ANSI base positions match.
The Fn key selects SMK layer 1. This is not a copy of the vendor effects,
macros or all secondary actions. Fn+Left/Right set animation direction;
Fn+F9 cycles SMK effects, PgUp/PgDn adjust brightness, -/= speed, Up/Down
colour. These local settings apply in autonomous mode.

Interface 1 adds HID usage page 0x59, usage 1, feature IDs 8?13.
Positions use approximate matrix spacing. SET_REPORT is reassembled on
8-byte EP0. Mode 0 accepts staged multi/range updates, flag 1 publishes;
mode 1 or a USB reset resumes SMK effects. Frames are not saved to EEPROM.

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
