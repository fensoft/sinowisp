# Zero X51 — 87-key ANSI, experimental

For USB **258a:001a REV_3061**, stock product `Gaming KB`, [SH68F881](../platforms/sh68f881.md).
The 4 KiB ISP at 0x7000 has MD5 `13df4ce2933f9654ffef80d6a3c27199`.
This is **not** the [ZUOYA X51](zuoya-x51.md) (258a:0016, SH68F89).
The images are incompatible. The Release NKRO LampArray build was tested on
one REV_3061 board: Windows detected the keyboard, media, LampArray and ISP
interfaces, and the user confirmed typing and backlighting worked.

On the first ISP reboot Windows reported a USB descriptor failure (Code 43).
After Sinowisp has finished writing and verifying, unplug the keyboard for
10 seconds and reconnect it if this happens. It then appeared as `SMK Zero X51`.

## Build and verification

From the SMK source root with the usual toolchain:

```sh
meson setup build-zero -Dbuildtype=release -Dnkro=enabled -Dlamparray=enabled -Dboot=disabled
ninja -C build-zero zero-x51_default_smk.hex
python3 tests/check_zero_x51.py build-zero/zero-x51_default_smk
```

An optional second argument to the check is a 28 KiB application or 32 KiB
full ISP dump from this revision. The check compares key and LED addresses
without requiring a firmware dump in the repository. The release workflow
names the application `zero-x51_default_lamparray.hex`.

Keep the original bootloader. The matching Sinowisp profile is
`re-k70-byk800` (same USB IDs and ISP signature). The application exposes the ISP feature
report (interface 1, ID 5) and jumps to 0x7F00. If it cannot enumerate,
the vendor bootloader does **not** provide SMK's S+M+K rescue chord.
Recovery may require an ICP programmer. Keep a verified stock backup.

## Controls

| Hold Fn with | Action |
| --- | --- |
| Esc (Rec) | Start a new lighting pattern in the selected CM slot, or save it |
| 1 / 2 / 3 | Recall and select CM1 / CM2 / CM3 |
| 4 | All keys lit at the current brightness |
| 5 / 6 / 7 | RTS (17 keys), FPS (9 keys), letters (26 keys) |
| F5 / F6 / F7 / F8 | Computer, browser home, email, calculator |
| F9 | Cycle radial, horizontal and vertical animations |
| F10 / F11 / F12 | Volume down, volume up, mute |
| End | Toggle F5–F12 shortcuts; hold Fn to invert while locked |
| Windows | Toggle Windows and Menu lock |
| Delete | Hold both keys for about 2 s to clear CM slots, locks and lighting settings |
| Page Down / Page Up | Decrease / increase brightness |

Select a slot with Fn+1, 2 or 3. Press Fn+Esc, release both keys, then tap
keys to toggle their lights on an initially empty pattern. Lock indicators
blink while editing. These presses do not type or record macros. Press
Fn+Esc again to save to nonvolatile memory. Outside CM mode Rec does nothing.
Fn itself is reserved for ending recording. The three factory presets use the
LED lists at 0x4B10, 0x4B21 and 0x4B2A. Function-key assignments follow the
physical legends, not the consumer shortcuts found in the original firmware.

These are SMK effects and shortcuts, not a clone of all factory functions.
LampArray uses 87 positions, not independently selectable RGB channels.
The driver lights a position when its peak scaled RGB value reaches 128.
The local brightness setting gates whole frames. Host mode takes precedence
over local effects except during the recording preview.

In host mode the dedicated Windows (lamp 86) and Scroll Lock (lamp 14)
outputs follow LampArray instead of the lock states. This only changes the
lights, not the locks. Returning to local mode or resetting USB restores the
indicators. To check the wiring, try black, Win only, Scroll only, then both
white, with recording off.

## Hardware evidence and first checks

Stock routines 0x07EB and 0x3714 scan active-low rows P2.1–3 and P4.4–6.
The [Thor driver](../../src/keyboards/genesis-thor-300/user_matrix.c) scans
P6.1–7, P7.0–7, P8.0–2 and P8.7. These are stock columns 1–18 and 23;
19–22 are the unused numpad. SMK renumbers the retained columns 0–18.
Stock key and LED tables start at 0x33EC and 0x347C. Modifier handling at
0x1EAE reads both right Shift and right Ctrl from 0x016A (P7.5).
The driver shares scan columns with the LEDs and blanks P1.0–2 and P5.0–2
before sampling. Lock outputs follow 0x4151, not the Thor LED labels.

On hardware, verify USB enumeration as `SMK Zero X51`, ISP accessibility,
all keys (especially backslash, Z through slash, right Shift and Windows),
the lock lights, Fn release order, and individually addressed lamps. Confirm
that disconnecting host lighting restores local effects.
