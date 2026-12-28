#include "kbdef.h"
#include "layout.h"
#include "user_layout.h"
#include "report.h"
#include "settings.h"
#include "led_effect.h"
#include "user_matrix.h"
#include "kb.h"
#include <stdint.h>

// clang-format off

#define LAYOUT_60( \
                   K00_0, K01_0, K02_0, K03_0, K04_0, K05_0, K06_0, K07_0, K08_0, K09_0, K10_0, K11_0, K12_0, K13_0, \
                   K00_1, K01_1, K02_1, K03_1, K04_1, K05_1, K06_1, K07_1, K08_1, K09_1, K10_1, K11_1, K12_1, K13_1, \
                   K00_2, K01_2, K02_2, K03_2, K04_2, K05_2, K06_2, K07_2, K08_2, K09_2, K10_2, K11_2, K13_2, \
                   K00_3, K01_3, K02_3, K03_3, K04_3, K05_3, K06_3, K07_3, K08_3, K09_3, K10_3, K12_3, \
                   K00_4, K01_4, K02_4,               K05_4,               K08_4, K09_4, K10_4, K13_4 \
                 ) { \
    { K00_0, K01_0, K02_0, K03_0, K04_0, K05_0, K06_0, K07_0, K08_0, K09_0, K10_0, K11_0, K12_0, K13_0 }, \
    { K00_1, K01_1, K02_1, K03_1, K04_1, K05_1, K06_1, K07_1, K08_1, K09_1, K10_1, K11_1, K12_1, K13_1 }, \
    { K00_2, K01_2, K02_2, K03_2, K04_2, K05_2, K06_2, K07_2, K08_2, K09_2, K10_2, K11_2, KC_NO, K13_2 }, \
    { K00_3, K01_3, K02_3, K03_3, K04_3, K05_3, K06_3, K07_3, K08_3, K09_3, K10_3, KC_NO, K12_3, KC_NO }, \
    { K00_4, K01_4, K02_4, KC_NO, KC_NO, K05_4, KC_NO, KC_NO, K08_4, K09_4, K10_4, KC_NO, KC_NO, K13_4 } \
}

#define _BL 0
#define _FL 1

const uint16_t keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [_BL] = LAYOUT_60(
        KC_ESC,  KC_1,    KC_2,    KC_3,    KC_4,    KC_5,    KC_6,    KC_7,    KC_8,    KC_9,    KC_0,    KC_MINS, KC_EQL,  KC_BSPC,
        KC_TAB,  KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,    KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,    KC_LBRC, KC_RBRC, KC_BSLS,
        KC_CAPS, KC_A,    KC_S,    KC_D,    KC_F,    KC_G,    KC_H,    KC_J,    KC_K,    KC_L,    KC_SCLN, KC_QUOT, KC_ENT,
        KC_LSFT, KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,    KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH, KC_RSFT,
        KC_LCTL, KC_LGUI, KC_LALT,                   KC_SPC,                    KC_RALT, KC_APP,  KC_RCTL, MO(_FL)
    ),
    [_FL] = LAYOUT_60(
        KC_GRV,  KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  KC_F11,  KC_F12,  FX_NEXT,
        MODE_NEXT, KC_WHOM, KC_MYCM, KC_MAIL, KC_MSEL, KC_CALC, _______, KC_PSCR, KC_SCRL, KC_PAUS, _______, BRI_DN,  BRI_UP,  _______,
        _______, KC_MPRV, KC_MNXT, KC_MPLY, KC_MSTP, _______, _______, KC_INS,  KC_HOME, KC_PGUP, SPD_DN,  SPD_UP,  _______,
        _______, KC_VOLU, KC_VOLD, KC_MUTE, _______, _______, _______, KC_DEL,  KC_END,  KC_PGDN, KC_UP,   _______,
        ARROW_TOGGLE, GUI_TOGGLE, _______,             HOLD_RESET,                KC_LEFT, KC_DOWN, KC_RGHT, _______
    )
};
// clang-format on

static uint8_t mode;
static bool gui_locked;
static volatile bool reset_held, reset_due;

uint8_t k61_fn_layer(bool down)
{
    if (!down) reset_held = false;
    return down;
}

// Count whole scans, not main-loop iterations. Save only from the main loop.
void user_matrix_scan_pre(void)
{
    static uint16_t held;
    if (!reset_held) {
        held = 0;
    } else if (held < 1500 && ++held == 1500) {
        reset_due = true;
    }
}

void kb_update(void)
{
    if (!reset_due) return;
    reset_due = false;
    gui_locked = false;
    mode = 0;
    k61_show_mode(mode);
    user_settings.led_effect = FX_RADIAL;
    user_settings.led_brightness = 4;
    user_settings.led_speed = 2;
    settings_mark_dirty();
}

uint8_t k61_resolve_layer(uint16_t base, uint8_t layer, bool pressed)
{
    // Base usages are unique bytes on this board. Keep the original layer
    // through release, even if Fn or the mode changed while a key was held.
    static uint8_t overlay[32];
    uint8_t index = (uint8_t)base >> 3;
    uint8_t mask = 1u << (base & 7);
    if (pressed) {
        if ((mode & K61_F_KEYS) && ((base >= KC_1 && base <= KC_0) || base == KC_MINS || base == KC_EQL))
            layer ^= 1;
        if ((mode & K61_ARROWS) && (base == KC_SLSH || base == KC_RALT || base == KC_APP || base == KC_RCTL))
            layer ^= 1;
        if (layer) overlay[index] |= mask;
        else overlay[index] &= (uint8_t)~mask;
    }
    return (overlay[index] & mask) != 0;
}

bool layout_process_record(uint16_t code, bool down)
{
    switch (code) {
        case GUI_TOGGLE:
            if (down) gui_locked = !gui_locked;
            return false;
        case KC_LGUI:
        case KC_APP:
            return !down || !gui_locked;
        case MODE_NEXT:
        case ARROW_TOGGLE:
            if (down) {
                mode = code == MODE_NEXT ? (mode + 1u) & K61_BOTH : mode ^ K61_ARROWS;
                k61_show_mode(mode);
            }
            return false;
        case HOLD_RESET:
            reset_held = down;
            return false;
        case BRI_UP:
        case BRI_DN:
        case SPD_UP:
        case SPD_DN: {
            if (!down) return false;
            uint8_t *level = (code == BRI_UP || code == BRI_DN) ?
                             &user_settings.led_brightness : &user_settings.led_speed;
            if (code == BRI_UP || code == SPD_UP) {
                if (*level == 4) return false;
                ++*level;
            } else {
                if (!*level) return false;
                --*level;
            }
            settings_mark_dirty();
            return false;
        }
        default:
            return true;
    }
}
