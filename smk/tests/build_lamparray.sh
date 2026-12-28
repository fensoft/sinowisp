#!/usr/bin/env bash
set -euo pipefail
build=${1:?build directory}
meson setup "$build" -Dlamparray=enabled -Dboot=disabled -Dbuildtype="${2:?build type}" -Dnkro="${3:?NKRO mode}"
meson compile -C "$build"
cc -Wall -Wextra -Werror tests/x51.c src/smk/lamp.c -o "$build/test-x51"
"$build/test-x51"
mkdir -p "$build/test-headers"
touch "$build/test-headers/sh68f89.h" "$build/test-headers/sfr.h"
cc -std=gnu2x -Wall -Wextra -Werror -D__bit=bool -D__xdata= -D__code= -DX51_LAMPARRAY \
    -I"$build/test-headers" -Isrc/smk -Isrc/sino51lib -Isrc/keyboards/ciy-x77 \
    -Isrc/user -Isrc/kb -D__reentrant= -O2 -ffunction-sections -Wl,--gc-sections \
    tests/x51_rgb.c src/smk/matrix.c src/smk/report.c src/keyboards/ciy-x77/kb.c \
    src/keyboards/ciy-x77/layouts/default/layout.c -o "$build/test-x51-rgb"
"$build/test-x51-rgb"
cc -std=gnu2x -Wall -Wextra -Werror -D__bit=bool -D__xdata= -D__code= -DX51_LAMPARRAY -DSMK_LAMPARRAY \
    -Itests/x51_hw -I"$build" -Isrc/smk -Isrc/sino51lib -Isrc/sino51lib/sh68f89 \
    -Isrc/keyboards/ciy-x77 -Isrc/user -Isrc/kb -ffunction-sections -Wl,--gc-sections \
    tests/x51_feedback.c src/keyboards/ciy-x77/kb.c -o "$build/test-x51-feedback"
"$build/test-x51-feedback"
thor=src/keyboards/genesis-thor-300
cc -std=gnu2x -Wall -Wextra -Werror -D__bit=bool -D__xdata= -D__code= -D__reentrant= -DZERO_X51 \
    -Itests/x51_hw -I"$build" -DSMK_LAMPARRAY -Isrc/smk -Isrc/sino51lib -Isrc/sino51lib/sh68f881 \
    -I"$thor" -Isrc/user -Isrc/kb -O2 -ffunction-sections -Wl,--gc-sections \
    tests/zero_x51.c src/smk/matrix.c src/smk/report.c "$thor/layouts/zero-x51/layout.c" \
    src/smk/led_effect.c "$build/zero-x51_default_led_geometry.c" -o "$build/test-zero-x51"
"$build/test-zero-x51"
k61=src/keyboards/eyooso-z11
cc -std=gnu2x -Wall -Wextra -Werror -D__bit=bool -D__xdata= -D__code= -D__reentrant= -DAPAYADO_K61 -DNKRO_ENABLE \
    -Itests/x51_hw -I"$build" -DSMK_LAMPARRAY -Isrc/smk -Isrc/sino51lib -Isrc/sino51lib/sh68f90 \
    -I"$k61" -Isrc/user -Isrc/kb -O2 -ffunction-sections -Wl,--gc-sections \
    tests/apayado_k61.c src/smk/matrix.c src/smk/report.c "$k61/layouts/apayado-k61/layout.c" \
    src/smk/led_effect.c "$build/apayado-k61_default_led_geometry.c" -o "$build/test-k61"
"$build/test-k61"
python3 tests/check_x51_priority.py "$build/ciy-x77_x51_smk"
python3 tests/check_lamparray.py "$build"
