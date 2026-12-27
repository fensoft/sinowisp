#include <stdint.h>
#include <stdbool.h>
#include "report.h"
#include "usb.h"
#include "keyboard.h"
#include "kbdef.h"
#ifdef X51_LAMPARRAY
#    include "lamp.h"
#endif

extern void indicators_next_effect();
extern void indicators_set_effect(uint8_t fx);
extern void indicators_step_brightness(bool up);
extern void indicators_step_speed(bool up);
extern void indicators_step_color(bool forward);
extern void indicators_factory_reset();

static __bit gui_locked;

#ifdef X51_LAMPARRAY
static __bit fn_locked;

uint8_t x51_resolve_layer(uint16_t base, uint8_t layer, bool pressed)
{
    if (base < KC_F1 || base > KC_F12) return layer;

    // Release the original usage even if Fn or Fn Lock changed while held.
    static uint16_t fn_row_overlay;
    const uint16_t mask = 1u << (base - KC_F1);
    if (pressed) {
        if ((layer != 0) != fn_locked) {
            fn_row_overlay |= mask;
        } else {
            fn_row_overlay &= ~mask;
        }
    }
    return (fn_row_overlay & mask) != 0;
}

// Stable wire IDs, independent of the internal keycode numbering. Zero stays local.
static const uint8_t rgb_commands[KB_SAFE_RANGE - FX_NEXT] = {
    [FX_NEXT - FX_NEXT] = 1,
    [BRI_UP - FX_NEXT] = 2,    [BRI_DN - FX_NEXT] = 3,
    [SPD_UP - FX_NEXT] = 4,    [SPD_DN - FX_NEXT] = 5,
    [CLR_FWD - FX_NEXT] = 6,   [CLR_BAK - FX_NEXT] = 7,
    [DIR_LEFT - FX_NEXT] = 8,  [DIR_RIGHT - FX_NEXT] = 9,
    [FX_SET_0 - FX_NEXT] = 10, [FX_SET_1 - FX_NEXT] = 11,
    [FX_SET_2 - FX_NEXT] = 12, [FX_SET_3 - FX_NEXT] = 13,
    [FX_SET_OFF - FX_NEXT] = 14, [FX_RST - FX_NEXT] = 15,
};
#endif

bool kb_process_record(uint16_t keycode, bool key_pressed)
{
#ifdef X51_LAMPARRAY
    if (lamp_host && keycode >= FX_NEXT && keycode < KB_SAFE_RANGE) {
        uint8_t command = rgb_commands[keycode - FX_NEXT];
        if (command) {
            if (key_pressed && !usb_suspended) {
                static __xdata report_extra_t event;
                event.raw[0] = REPORT_ID_X51_RGB;
                event.raw[1] = command;
                ++event.raw[2];
                usb_send_extra(&event);
            }
            return false;
        }
    }
#endif
    switch (keycode) {
#ifdef X51_LAMPARRAY
        case FN_LOCK:
            if (key_pressed) {
                fn_locked = !fn_locked;
                x51_show_lock(FN_LOCK, fn_locked);
            }
            return false;
        case DIR_LEFT:
        case DIR_RIGHT: {
            extern bool x51_reverse;
            if (key_pressed) x51_reverse = keycode == DIR_RIGHT;
            return false;
        }
#endif
        case GUI_LOCK:
            if (key_pressed) {
                gui_locked = !gui_locked;
#ifdef X51_LAMPARRAY
                x51_show_lock(GUI_LOCK, gui_locked);
#endif
            }
            return false;
        case FX_NEXT:
            if (key_pressed) {
                indicators_next_effect();
            }
            return false;
        case FX_SET_0:
        case FX_SET_1:
        case FX_SET_2:
        case FX_SET_3:
        case FX_SET_OFF:
            if (key_pressed) {
                indicators_set_effect((uint8_t)(keycode - FX_SET_0));
            }
            return false;
        case BRI_UP:
        case BRI_DN:
            if (key_pressed) {
                indicators_step_brightness(keycode == BRI_UP);
            }
            return false;
        case SPD_UP:
        case SPD_DN:
            if (key_pressed) {
                indicators_step_speed(keycode == SPD_UP);
            }
            return false;
        case CLR_FWD:
        case CLR_BAK:
            if (key_pressed) {
                indicators_step_color(keycode == CLR_FWD);
            }
            return false;
        case FX_RST:
            if (key_pressed) {
                indicators_factory_reset();
            }
            return false;
        default:
            break;
    }

    // press only: a release still has to clear a Gui held from before the toggle
    if (gui_locked && key_pressed && (keycode == KC_LGUI || keycode == KC_RGUI || keycode == KC_APP)) {
        return false;
    }

    return true;
}

void kb_send_report(__xdata report_keyboard_t *report)
{
    usb_send_report(report);
}

void kb_send_nkro(__xdata report_nkro_t *report)
{
    usb_send_nkro(report);
}

void kb_send_extra(__xdata report_extra_t *report)
{
    usb_send_extra(report);
}
