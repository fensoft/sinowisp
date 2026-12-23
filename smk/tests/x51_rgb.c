// Exercise the real key handler with a recording USB transport and local effects.
#include <assert.h>
#include <stdio.h>
#include "kbdef.h"
#include "lamp.h"
#include "usb.h"

bool kb_process_record(uint16_t keycode, bool pressed);
volatile bool lamp_host;
bool x51_reverse, usb_suspended;
static unsigned sent, local;
static uint8_t last[3];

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
    assert(!kb_process_record(GUI_LOCK, true));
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
}
