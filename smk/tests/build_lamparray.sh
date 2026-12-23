#!/usr/bin/env bash
set -euo pipefail
build=${1:?build directory}
meson setup "$build" -Dlamparray=enabled -Dboot=disabled -Dbuildtype="${2:?build type}" -Dnkro="${3:?NKRO mode}"
meson compile -C "$build"
cc -Wall -Wextra -Werror tests/x51.c src/smk/lamp.c -o "$build/test-x51"
"$build/test-x51"
python3 tests/check_x51_priority.py "$build/ciy-x77_x51_smk"
python3 tests/check_lamparray.py "$build"
