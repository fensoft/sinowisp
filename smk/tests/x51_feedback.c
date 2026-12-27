// Exercise the real PWM scan with simulated registers and a populated framebuffer.
#include <assert.h>
#include <stdio.h>
#include "kb.h"
#define LED_GEOMETRY_HEADER "ciy-x77_x51_led_geometry.h"
#include "indicators.c"

user_settings_t user_settings;
volatile bool lamp_host, usb_suspended;
uint8_t kb_p4_shadow;
const uint8_t kb_col_masks[MATRIX_COLS] = {0};
void pca_hold(void) {}
void pca_release(void) {}
void settings_save(void) { assert(0); }
void usb_send_extra(report_extra_t *report) { (void)report; assert(0); }

static void toggle(uint16_t code)
{
    assert(!kb_process_record(code, true));
    assert(!kb_process_record(code, false));
}

static void frame(int win, int end, bool background)
{
    for (unsigned col = 0; col < MATRIX_COLS; ++col) {
        for (unsigned group = 0; group < 2; ++group) {
            indicators_pre_update();
            indicators_update_step(NULL, 0);
            int pixel = col == 1 && group == 1 ? win : col == 16 && group == 0 ? end : -1;
            if (!background && pixel < 0 && !(P4 & LED_ENABLES)) continue;
            assert((P4 & LED_ENABLES) == (group ? _P4_5 : _P4_4));
            assert(P1CPL0 == (background ? 42 : 0) && P2CPL0 == (background ? 42 : 0));
            assert(P3CPL1 == (background && pixel < 0 ? 42 : 0));
            assert(P0CPL0 == (pixel == 1 ? 255 : 0)); // red
            assert(P0CPL1 == (pixel == 2 ? 255 : 0)); // green
        }
    }
}

int main(void)
{
    for (unsigned col = 0; col < MATRIX_COLS; ++col)
        for (unsigned row = 0; row < MATRIX_ROWS; ++row)
            led_fb[col][row][0] = 42;
    user_settings.led_effect = FX_OFF;
    lamp_host = true;
    frame(-1, -1, true);
    toggle(GUI_LOCK);
    frame(1, -1, true);
    toggle(GUI_LOCK); // restart immediately, now green
    toggle(FN_LOCK);
    for (unsigned i = 0; i < 150; ++i) {
        bool on = i % 50 < 25;
        frame(on ? 2 : 0, on ? 1 : 0, true);
    }
    frame(-1, -1, true);
    lamp_host = false; // no stale background when local lighting is off
    toggle(FN_LOCK);
    frame(-1, 2, false);
    user_settings.led_effect = FX_SOLID;
    frame(-1, 2, true);
    puts("X51 lock feedback: PWM colours, timing, restart, host/local/off passed");
}
