# APAYADO K61 — 61-key ANSI, experimental

For the wired **258a:013b REV_2001** with stock product `USB Keyboard`.
The 4 KiB ISP at 0x7000 has MD5 `f7e71254659953fd1d139b815fd9880b`,
consistent with SH68F903A. The chip marking and wiring are not confirmed.
The initial and Fn+Tab Release NKRO builds were flashed and verified by
readback on one K61, including re-entry into the stock ISP from SMK.
Windows enumerated the keyboard and all 61 LampArray cells. Physical key
and LED behaviour still needs testing. Other keyboards, including the Dierya DK68SE,
share these IDs. Their firmware images are not interchangeable.

## Application and recovery

Keep the stock ISP. The application uses at most 0x6C00 bytes of code,
then two 512-byte sectors for settings and the boot marker. The original
ISP feature (interface 1, ID 5) enters at **0x7B00**, not 0x7F00 or 0xFF00.
The Sinowisp profile `dierya-dk68se` describes the ISP transport and memory
geometry only. There is no K61 replacement bootloader or S+M+K rescue chord.
Preserve the stock dump and establish ICP recovery before testing: if the
application fails to enumerate, USB reflashing may no longer be possible.

## Build and verification

From the SMK root:

```sh
meson setup build-k61 -Dbuildtype=release -Dnkro=enabled -Dlamparray=enabled -Dboot=disabled
ninja -C build-k61 apayado-k61_default_smk.hex
python3 tests/check_apayado_k61.py build-k61/apayado-k61_default_smk
```

An optional second argument is the stock REV_2001 28 KiB application or
32 KiB ISP dump. It checks the linked layout against the stock key records,
LED indices, column selection, drive settings and ISP jump. Full LampArray CI
also runs the host-side controls and PWM tests and packages
`apayado-k61_default_lamparray.hex`. No stock binary is needed in CI.

## Mapping

Stock 0x464D scans 14 columns (P1.4–5, P2.0–5, P3.0–5). SMK rows 0–4
correspond to stock rows 1–5 (P7.1–3, P5.3–4), with LED rows P6.1–5.
Stock row 0 is empty. Exclude C12/R3 and C13/R4 (ISO candidates, stock
coordinates). Fn is C13/R5, not the Z11's Fn position. The stock table at
0x6A00 uses 6 × column + row, while LED table 0x46CD uses 21 × row + column.
The K61 shares the Z11 scanner and PWM register mapping, but uses the
stock drive value 0x02, period 0x0573 and staggered edges from 0x474B.
The Z11's separate Caps output P0.3 is not driven.

## Controls

**Fn + Tab** cycles 0 → 1 → 2 → 3 → 0. Power-up and reset select mode 0.
Hold Fn to temporarily reverse either group. Keys held through a mode
change release their original usage. Tab without Fn still types Tab.

| Mode | 1 through = | Slash / Right Alt / Menu / Right Ctrl | Three blinks |
| --- | --- | --- | --- |
| 0 | Normal | Normal | None |
| 1 | F1–F12 | Normal | F-key row only |
| 2 | Normal | Up / Left / Down / Right | Arrow keys only |
| 3 | F1–F12 | Up / Left / Down / Right | Both groups together |

Feedback temporarily overrides only the locked keys, including with the
backlight off or LampArray active. Esc and Backspace never join the F-key
group. A new mode replaces any unfinished blink sequence.

| Hold Fn with | Action |
| --- | --- |
| Esc; 1 through = | Grave; F1–F12 |
| Q / W / E / R / T | Browser home / computer / mail / media / calculator |
| A / S / D / F | Previous / next / play-pause / stop |
| Z / X / C | Volume up / down / mute |
| U / I / O | Print Screen / Scroll Lock / Pause |
| J / K / L | Insert / Home / Page Up |
| M / comma / period | Delete / End / Page Down |
| Slash / Right Alt / Menu / Right Ctrl | Up / Left / Down / Right |
| Left Ctrl | Toggle only the arrow lock (0 ↔ 2, 1 ↔ 3) |
| Left Windows | Toggle Windows and Menu lock |
| Backspace | Cycle radial, horizontal, vertical, solid and off |
| Left / right bracket | Decrease / increase brightness |
| Semicolon / quote | Slow down / speed up |
| Space | Hold both for 1,500 scans to reset lighting and locks |

Lighting settings persist; locks reset at power-up. These are SMK effects,
not the twelve vendor presets. In autonomous mode Caps Lock highlights its
own key (dark against solid light). In host mode all 61 cells, including Caps,
follow the peak of the intensity-scaled RGB channels. Fn lighting changes
adjust the saved local settings, not the host frame.

Hardware checks still needed: mode changes, key positions
and rollover, LED polarity and current, Caps, single-lamp addressing at all
corners, and return to autonomous mode. The shared SH68F90 register definitions
are inferred from the stock code, not a verified SH68F903A datasheet.
