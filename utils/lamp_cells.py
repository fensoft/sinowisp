"""Emit row-major lamp IDs for populated positions, including repeated keys."""
import re
import sys
from pathlib import Path

from boot_chord_gen import read_paren, split_args, strip_comments

layout, rows, cols = sys.argv[1:]
rows, cols = int(rows), int(cols)
text = strip_comments(Path(layout).read_text())
macro = re.search(r"#\s*define\s+LAYOUT_\w+\s*\(", text)
if not macro:
    raise SystemExit(f"{layout}: missing layout macro")
params, _ = read_paren(text, macro.end() - 1)
cells = []
for param in split_args(params):
    match = re.fullmatch(r"K(\d+)_(\d+)", param)
    if not match:
        raise SystemExit(f"{layout}: unexpected position {param}")
    col, row = map(int, match.groups())
    if col >= cols or row >= rows:
        raise SystemExit(f"{layout}: {param} outside matrix")
    cells.append(row * cols + col)
if not cells or len(set(cells)) != len(cells) or rows * cols > 255:
    raise SystemExit(f"{layout}: invalid lamp matrix")
print(f'_Static_assert(MATRIX_ROWS == {rows} && MATRIX_COLS == {cols}, "lamp geometry");')
print("static const uint8_t cells[] = {" + ",".join(map(str, sorted(cells))) + "};")
