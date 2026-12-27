// Exercise the real key handler with a recording USB transport and local effects.
#include <assert.h>
#include <stdio.h>
#include "kbdef.h"
#include "matrix.h"
#include "lamp.h"
#include "usb.h"

bool kb_process_record(uint16_t keycode, bool pressed);
volatile bool lamp_host;
bool x51_reverse, usb_suspended;
static unsigned sent, local;
static uint8_t last[3];
extern uint8_t matrix[MATRIX_COLS];
extern volatile bool matrix_updated;
static uint16_t consumer;

bool layout_process_record(uint16_t code, bool down) { (void)code; (void)down; return true; }
void host_consumer_send(uint16_t usage) { consumer = usage; }
void host_system_send(uint16_t usage) { (void)usage; assert(0); }
void host_keyboard_send(report_keyboard_t *report) { (void)report; }

static void key(unsigned row, unsigned col, bool down)
{
    if (down) matrix[col] |= 1u << row;
    else matrix[col] &= ~(1u << row);
    matrix_updated = true;
    assert(matrix_task());
}

static void test_fn_lock(void)
{
    matrix_init();
    key(0, 14, true); // F12
    assert(is_key_pressed(&keyboard_report, KC_F12));
    key(0, 14, false);
    key(5, 9, true); // Fn
    key(2, 16, true); // End
    key(2, 16, false);
    key(5, 9, false);
    const uint8_t cols[] = {2, 3, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14};
    const uint16_t usages[] = {
        AL_LOCAL_BROWSER, AC_HOME, AL_EMAIL, AL_CALCULATOR, TRANSPORT_STOP, TRANSPORT_PREV_TRACK,
        TRANSPORT_PLAY_PAUSE, TRANSPORT_NEXT_TRACK, 0, AUDIO_VOL_DOWN, AUDIO_VOL_UP, AUDIO_MUTE
    };
    const unsigned before = sent;
    for (unsigned i = 0; i < sizeof cols; ++i) {
        key(0, cols[i], true);
        assert(consumer == usages[i]);
        if (KC_F1 + i == KC_F9) assert(sent == before + 1 && last[1] == 1);
        key(0, cols[i], false);
        assert(consumer == 0);
        key(5, 9, true);
        key(0, cols[i], true);
        assert(is_key_pressed(&keyboard_report, KC_F1 + i));
        key(0, cols[i], false);
        key(5, 9, false);
    }
    assert(sent == before + 1);
    key(0, 14, true);
    assert(consumer == AUDIO_MUTE);
    key(5, 9, true); // Release mute with Fn held: no stuck media key.
    key(0, 14, false);
    assert(consumer == 0);
    key(0, 14, true);
    assert(is_key_pressed(&keyboard_report, KC_F12));
    key(0, 14, false);
    key(5, 9, false);
    key(2, 16, true);
    assert(is_key_pressed(&keyboard_report, KC_END));
    key(2, 16, false);
    key(5, 1, true); // Windows is independent of Fn Lock.
    assert(get_mods() == MOD_BIT(KC_LGUI));
    key(5, 1, false);
    key(0, 12, true); // F10
    assert(consumer == AUDIO_VOL_DOWN);
    key(5, 9, true);
    key(2, 16, true); // Unlock while volume down is held.
    key(2, 16, false);
    key(5, 9, false);
    key(0, 12, false);
    assert(consumer == 0);
    key(0, 12, true);
    assert(is_key_pressed(&keyboard_report, KC_F10));
    key(0, 12, false);
    puts("X51 Fn Lock: toggle, override, releases and ordinary keys passed");
}

void usb_send_extra(report_extra_t *report)
{
    ++sent;
    for (unsigned i = 0; i < sizeof last; ++i) last[i] = report->raw[i];
}
void usb_send_report(report_keyboard_t *report) { (void)report; }
void usb_send_nkro(report_nkro_t *report) { (void)report; }
void indicators_next_effect(void) { ++local; }
void indicators_set_effect(uint8_t fx) { (void)fx; ++local; }
void indicators_step_brightness(bool up) { (void)up; ++local; }
void indicators_step_speed(bool up) { (void)up; ++local; }
void indicators_step_color(bool forward) { (void)forward; ++local; }
void indicators_factory_reset(void) { ++local; }
void x51_show_lock(uint16_t code, bool locked) { (void)code; (void)locked; }

int main(void)
{
    const uint16_t commands[] = {
        FX_NEXT, BRI_UP, BRI_DN, SPD_UP, SPD_DN, CLR_FWD, CLR_BAK,
        DIR_LEFT, DIR_RIGHT, FX_SET_0, FX_SET_1, FX_SET_2, FX_SET_3, FX_SET_OFF, FX_RST
    };
    assert(!kb_process_record(FX_NEXT, true));
    assert(local == 1 && sent == 0);
    lamp_host = true;
    for (unsigned i = 0; i < sizeof commands / sizeof *commands; ++i) {
        assert(!kb_process_record(commands[i], true));
        assert(!kb_process_record(commands[i], false));
        assert(sent == i + 1 && last[0] == 14 && last[1] == i + 1 && last[2] == sent);
        assert(local == 1 && !x51_reverse);
    }
    assert(kb_process_record(KC_F9, true));
    assert(kb_process_record(KC_VOLU, true));
    matrix_init();
    key(5, 9, true);
    key(5, 1, true);
    key(5, 1, false);
    key(5, 9, false);
    assert(!kb_process_record(KC_LGUI, true));
    assert(kb_process_record(KC_LGUI, false));
    assert(!kb_process_record(GUI_LOCK, true));
    assert(kb_process_record(KC_LGUI, true));
    usb_suspended = true;
    assert(!kb_process_record(FX_NEXT, true));
    usb_suspended = false;
    assert(sent == 15);
    for (unsigned i = 16; i <= 257; ++i) {
        assert(!kb_process_record(FX_NEXT, true));
        assert(!kb_process_record(FX_NEXT, false));
        assert(sent == i && last[1] == 1 && last[2] == (uint8_t)i);
    }
    lamp_host = false;
    assert(!kb_process_record(DIR_RIGHT, true));
    assert(!kb_process_record(BRI_UP, true));
    assert(x51_reverse && local == 2 && sent == 257);
    puts("X51 RGB: 15 commands, local/host routing and sequence wrap passed");
    lamp_host = true;
    test_fn_lock();
}
