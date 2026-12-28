#include <stdint.h>
#include <stdbool.h>
#include "report.h"
#include "usb.h"
#include "keyboard.h"
#include "host.h"
#include "kbdef.h"

extern void indicators_next_effect();
extern void indicators_set_effect(uint8_t fx);
extern void indicators_step_brightness(bool up);
extern void indicators_step_speed(bool up);

static __bit keyboard_locked;
static __bit gui_locked;
static __bit wasd_swapped;

#ifdef ZERO_X51
#    include "settings.h"
#    include "led_effect.h"
#    include <string.h>
static __bit fn_locked;
static __bit reset_armed;
static uint8_t reset_start;
extern uint8_t matrix[MATRIX_COLS];
extern void indicators_factory_reset(void);

// Remember the press layer until key-up, even if Fn was released first.
uint8_t zero_resolve_layer(uint16_t base, uint8_t layer, bool pressed)
{
    static uint8_t shortcuts;
    if (base < KC_F5 || base > KC_F12) {
        return layer;
    }
    uint8_t mask = (uint8_t)(1u << (base - KC_F5));
    if (pressed) {
        if ((layer != 0) != fn_locked) {
            shortcuts |= mask;
        } else {
            shortcuts &= ~mask;
        }
    }
    return (shortcuts & mask) != 0;
}

#ifdef SMK_LAMPARRAY
#    include "lamp.h"

static bool host_lit(const volatile uint8_t *rgb)
{
    return (rgb[0] | rgb[1] | rgb[2]) >= LED_ON_THRESHOLD;
}
#endif

// Stock 0x4151 mirrors the three USB lock bits on active-high P1 and
// active-low P3. Page 1 aliases these ports to matrix columns P6/P8.
void indicators_render(void)
{
    uint8_t state = zero_recording ? ((zero_scans & 16) ? 7 : 0) : keyboard_state.led_state;
    bool win = !gui_locked;
    bool scroll = (state & 4) != 0;
#ifdef SMK_LAMPARRAY
    // The scan alone cannot control these dedicated outputs. Follow the
    // published pixels without changing the actual GUI or Scroll Lock state.
    if (lamp_host && !zero_recording) {
        win = host_lit(lamp_rgb[5][18]);   // Left GUI, lamp 86
        scroll = host_lit(lamp_rgb[0][16]); // Scroll Lock, lamp 14
    }
#endif
    uint8_t saved_page = INSCON;
    sfr_page_0();
    P1_5 = (state & 1) != 0;
    P1_6 = (state & 2) != 0;
    P1_7 = scroll;
    P3_4 = !win;
    P3_5 = !scroll;
    P3_6 = !(state & 2);
    P3_7 = !(state & 1);
    INSCON = saved_page;
}

// About two seconds at 8 ms per scan plus 19 half-millisecond LED slots.
// Check both physical keys: either can be released first. Never save in the ISR.
void kb_update(void)
{
    if (!reset_armed) return;
    if (!(matrix[9] & (1u << 5)) || !(matrix[15] & (1u << 2))) {
        reset_armed = false;
    } else if ((uint8_t)(zero_scans - reset_start) >= 114) {
        reset_armed = false;
        gui_locked = fn_locked = false;
        memset(user_settings.cm, 0, sizeof user_settings.cm);
        indicators_factory_reset();
    }
}
#endif

// swapped both ways at once, so the arrows type WASD while WASD moves the cursor
static uint8_t wasd_swap(uint16_t keycode)
{
    switch (keycode) {
        case KC_W:
            return KC_UP;
        case KC_S:
            return KC_DOWN;
        case KC_A:
            return KC_LEFT;
        case KC_D:
            return KC_RGHT;
        case KC_UP:
            return KC_W;
        case KC_DOWN:
            return KC_S;
        case KC_LEFT:
            return KC_A;
        case KC_RGHT:
            return KC_D;
        default:
            return 0;
    }
}

// changing report format mid-stream strands whatever the host still thinks is held
static void release_everything(void)
{
    clear_keys();
    clear_mods();
    send_keyboard_report();
}

bool kb_process_record(uint16_t keycode, bool key_pressed)
{
    // the toggles come first so the lock can always be undone
    switch (keycode) {
#ifdef ZERO_X51
        case RESET_HOLD:
            if (key_pressed) {
                reset_start = zero_scans;
                reset_armed = true;
            }
            return false;
        case CM_REC:
            if (key_pressed) {
                reset_armed = false;
                zero_toggle_record();
                if (zero_recording) {
                    release_everything();
                    host_consumer_send(0);
                }
            }
            return false;
        case CM_1:
        case CM_2:
        case CM_3:
        case RTS:
        case FPS:
        case LETTERS:
            if (key_pressed) {
                indicators_set_effect((uint8_t)(ZERO_CM_FIRST + (keycode - CM_1)));
            }
            return false;
        case FN_LOCK:
            if (key_pressed) {
                fn_locked = !fn_locked;
            }
            return false;
#endif
        case KB_LOCK:
            if (key_pressed) {
                keyboard_locked = !keyboard_locked;
                release_everything();
                // While locked, the matching media key-up will be ignored.
                host_consumer_send(0);
            }
            return false;
        case GUI_LOCK:
            if (key_pressed) {
                gui_locked = !gui_locked;
            }
            return false;
        case NKRO_TG:
            if (key_pressed) {
                release_everything();
                keymap_config.nkro = !keymap_config.nkro;
            }
            return false;
        case WASD_TG:
            if (key_pressed) {
                // Release the old mapping before key-up starts using the new one.
                clear_keys();
                send_keyboard_report();
                wasd_swapped = !wasd_swapped;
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
        default:
            break;
    }

    if (keyboard_locked) {
        return false;
    }

    // press only: a release still has to clear a Gui held from before the toggle
    if (gui_locked && key_pressed && (keycode == KC_LGUI || keycode == KC_RGUI || keycode == KC_APP)) {
        return false;
    }

    if (wasd_swapped) {
        uint8_t swapped = wasd_swap(keycode);
        if (swapped) {
            if (key_pressed) {
                add_key(swapped);
            } else {
                del_key(swapped);
            }
            send_keyboard_report();
            return false;
        }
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
