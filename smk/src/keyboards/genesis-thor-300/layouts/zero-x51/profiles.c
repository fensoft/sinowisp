#include "kbdef.h"
#include "layout.h"
#include "led_effect.h"
#include "settings.h"
#include "user_matrix.h"
#include <string.h>

// Stock 0x4B10, 0x4B21, 0x4B2A: LED index = 24 * row + physical column.
// Transpose once into the driver's six anode bits per compact TKL column.
const __code uint8_t zero_presets[3][MATRIX_COLS] = {
    {0x20, 0x0f, 0x0e, 0x0e, 0x0e, 0x12, 0x02}, // RTS
    {0, 9, 12, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 32, 48, 32}, // FPS
    {0, 28, 28, 28, 28, 28, 28, 28, 12, 12, 4}, // A-Z
};

volatile bool zero_recording;
volatile uint8_t zero_scans;
static uint8_t slot;

_Static_assert(sizeof user_settings.cm[0] == MATRIX_COLS, "CM column count");

void user_matrix_scan_post(void)
{
    ++zero_scans;
}

uint8_t zero_pattern(uint8_t effect, uint8_t col)
{
    if (effect < ZERO_CM_FIRST || effect > ZERO_LAST) return 0;
    if (effect < ZERO_PRESET_FIRST) return user_settings.cm[effect - ZERO_CM_FIRST][col];
    return zero_presets[effect - ZERO_PRESET_FIRST][col];
}

void zero_toggle_record(void)
{
    if (zero_recording) {
        zero_recording = false;
        settings_save();
    } else if (user_settings.led_effect >= ZERO_CM_FIRST && user_settings.led_effect < ZERO_PRESET_FIRST) {
        slot = user_settings.led_effect - ZERO_CM_FIRST;
        memset(user_settings.cm[slot], 0, MATRIX_COLS);
        zero_recording = true;
    }
}

// Record switch positions, not keycodes or macros. Fn itself stays available
// to finish recording. Suppress typing and all other shortcuts during editing.
bool zero_capture_position(uint8_t row, uint8_t col, uint8_t layer, bool pressed)
{
    if (!zero_recording) return false;
    uint16_t key = keymaps[0][row][col];
    if (layer && key == KC_ESC) return false;
    if (pressed && !layer && key != KC_NO) {
        user_settings.cm[slot][col] ^= (uint8_t)(1u << row);
    }
    return true;
}
