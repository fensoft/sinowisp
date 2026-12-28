// Simulated SH68F881 ports and real matrix, layout and report handling.
#include <assert.h>
#include <stdio.h>
#include "matrix.h"
#include "kb.c"
#include "user_matrix.c"
#include "layouts/zero-x51/profiles.c"
#define LED_GEOMETRY_HEADER "zero-x51_default_led_geometry.h"
#include "layouts/default/indicators.c"
#define LAMP_CELLS_HEADER "zero-x51_default_lamp_cells.h"
#include "lamp.c"

extern uint8_t matrix[MATRIX_COLS];
extern volatile bool matrix_updated;
volatile keyboard_state_t keyboard_state;
keymap_config_t keymap_config;
static uint16_t consumer;
user_settings_t user_settings;
void lamp_blank_scan(void) {}

bool layout_process_record(uint16_t code, bool down) { (void)code; (void)down; return true; }
void host_consumer_send(uint16_t usage) { consumer = usage; }
void host_system_send(uint16_t usage) { (void)usage; assert(0); }
void host_keyboard_send(report_keyboard_t *report) { (void)report; }
static user_settings_t saved;
static unsigned saves;
void settings_save(void) { saved = user_settings; ++saves; }
bool settings_load(void) { if (saves) user_settings = saved; return saves != 0; }

static void report(const uint8_t *data, uint8_t len)
{
    assert(lamp_begin(data[0], len));
    while (len > 8) {
        assert(lamp_chunk(data, 8) == 0);
        data += 8;
        len -= 8;
    }
    assert(lamp_chunk(data, len) == 1);
    lamp_publish();
}

static void check_lock_lamps(void)
{
    const uint8_t host[] = {LA_CONTROL, 0}, local[] = {LA_CONTROL, 1};
    const uint8_t select_win[] = {LA_SELECT, 86, 0}, select_scroll[] = {LA_SELECT, 14, 0};
    report(select_win, sizeof select_win);
    assert(lamp_get(LA_INFO) == 29 && lamp_buf[28] == KC_LGUI);
    report(select_scroll, sizeof select_scroll);
    assert(lamp_get(LA_INFO) == 29 && lamp_buf[28] == KC_SCRL);
    report(host, sizeof host);
    uint8_t multi[51] = {LA_MULTI, 2, 1, 86, 0, 14, 0};
    multi[22] = multi[26] = 255;
    for (unsigned bits = 0; bits < 4; ++bits) {
        bool win = bits & 1, scroll = bits & 2;
        multi[21] = win ? 128 : 127;
        multi[24] = scroll ? 255 : 0;
        report(multi, sizeof multi);
        assert(lamp_rgb[5][18][2] == multi[21] && lamp_rgb[0][16][1] == multi[24]);
        for (unsigned locks = 0; locks < 4; ++locks) {
            keyboard_state.led_state = (locks & 2) ? 7 : 3;
            gui_locked = locks & 1;
            indicators_render();
            assert(P3_4 == !win);
            assert(P3_5 == !scroll && P1_7 == scroll);
            assert(P1_6 && !P3_6 && P1_5 && !P3_7);
            assert(INSCON == 0xc3);
        }
    }
    const uint8_t off[] = {LA_RANGE, 1, 0, 0, 86, 0, 0, 0, 0, 255};
    zero_recording = true;
    zero_scans = 0;
    indicators_render();
    assert(P3_4 && P3_5 && !P1_7); // recording owns the indicators
    zero_recording = false;
    report(off, sizeof off);
    indicators_render();
    assert(P3_4 && P3_5 && !P1_7);
    report(local, sizeof local);
    indicators_render();
    assert(P3_4 && !P3_5 && P1_7);
    gui_locked = false;
    report(host, sizeof host);
    indicators_render();
    assert(P3_4 && P3_5 && !P1_7);
    lamp_reset();
    indicators_render();
    assert(!P3_4 && !P3_5 && P1_7);
}

static void check_lights(void)
{
    lamp_host = true;
    user_settings.led_effect = FX_OFF;
    user_settings.led_brightness = LED_BRIGHTNESS_LEVELS - 1;
    lamp_rgb[5][18][2] = 128; // GUI, last column on P8.7
    lamp_rgb[2][13][0] = 255; // backslash
    lamp_rgb[1][13][1] = 127; // below threshold
    for (unsigned i = 0; i < MATRIX_ROWS * MATRIX_COLS; ++i) {
        indicators_pre_update();
        indicators_update_step(NULL, 0);
    }
    for (unsigned col = 0; col < MATRIX_COLS; ++col) {
        indicators_pre_update();
        assert(!(P1 & 7) && !(P5 & 7));
        assert(P6 == 255 && P7 == 255 && P8 == 255);
        assert(indicators_update_step(NULL, 0) == (col == 18));
        assert((P1 & 7) == (col == 13 ? 4 : 0));
        assert((P5 & 7) == (col == 18 ? 4 : 0));
        if (col == 18) assert(P8 == 0x7f);
        assert(INSCON == 0xc3);
    }
    lamp_host = false;
    indicators_pre_update();
    assert(!indicators_update_step(NULL, 0));
    assert(!(P1 & 7) && !(P5 & 7));
}

static void key(unsigned row, unsigned col, bool down)
{
    if (down) matrix[col] |= 1u << row;
    else matrix[col] &= ~(1u << row);
    matrix_updated = true;
    assert(matrix_task());
}

static void tap(unsigned row, unsigned col)
{
    key(row, col, true);
    key(row, col, false);
}

static void chord(unsigned row, unsigned col)
{
    key(5, 9, true);
    tap(row, col);
    key(5, 9, false);
}

static void check_profiles(void)
{
    chord(0, 1); // Rec outside a custom slot is ignored.
    assert(!zero_recording);
    for (unsigned slot = 0; slot < 3; ++slot) {
        chord(1, slot+1);
        unsigned before = saves;
        chord(0, 1);
        assert(zero_recording);
        key(3, slot+1, true);
        assert(!keyboard_report.keys[0] && !keyboard_report.mods);
        key(3, slot+1, false);
        tap(0, 14);
        tap(0, 14);
        assert(!consumer && saves == before);
        chord(0, 1);
        assert(!zero_recording && saves == before+1);
    }
    memset(&user_settings, 0, sizeof user_settings);
    indicators_start(); // simulated power cycle
    for (unsigned slot = 0; slot < 3; ++slot) {
        chord(1, slot+1);
        for (unsigned col = 0; col < MATRIX_COLS; ++col) {
            assert(zero_pattern(user_settings.led_effect, col) == (col == slot+1 ? 8 : 0));
        }
    }
    for (unsigned i = 0; i < 3; ++i) {
        chord(1, 5+i);
        assert(user_settings.led_effect == ZERO_PRESET_FIRST+i);
    }
    key(5, 9, true);
    key(2, 15, true);
    key(5, 9, false);
    kb_update();
    key(2, 15, false);
    assert(user_settings.cm[0][1] == 8); // short chord cannot wipe recordings
    zero_scans = 240; // wrap the scan counter during the hold
    key(5, 9, true);
    key(2, 15, true);
    unsigned before = saves;
    for (unsigned i = 0; i < 140; ++i) {
        user_matrix_scan_post();
        kb_update();
    }
    assert(saves == before+1 && user_settings.led_effect == FX_RADIAL);
    assert(!user_settings.cm[0][1] && !user_settings.cm[1][2] && !user_settings.cm[2][3]);
    assert(!gui_locked && !fn_locked);
    key(2, 15, false);
    key(5, 9, false);
}

int main(void)
{
    INSCON = 0xc3;
    user_matrix_cols_deselect_all();
    for (unsigned col = 0; col < 19; ++col) {
        unsigned pin = col == 18 ? 23 : col + 1;
        user_matrix_col_select(col);
        assert((P6 | (P7 << 8) | (P8 << 16)) == (int)(0xffffffu ^ (1u << pin)));
        user_matrix_col_deselect(col);
        assert(INSCON == 0xc3);
    }
    for (unsigned rows = 0; rows < 64; ++rows) {
        P2 = (rows & 7) << 1;
        P4 = (rows & 56) << 1;
        assert(user_matrix_read_rows() == (0xc0 | rows));
        assert(INSCON == 0xc3);
    }
    for (unsigned state = 0; state < 8; ++state) {
        keyboard_state.led_state = state;
        indicators_render();
        assert((P1_5 | P1_6 << 1 | P1_7 << 2) == (int)state);
        assert((P3_7 | P3_6 << 1 | P3_5 << 2) == (int)(7 ^ state));
        assert(INSCON == 0xc3);
    }
    matrix_init();
    key(5, 9, true); // Fn
    key(5, 18, true);
    key(5, 18, false);
    indicators_render();
    assert(P3_4 && !keyboard_report.mods);
    const uint16_t usages[] = {AL_LOCAL_BROWSER, AC_HOME, AL_EMAIL, AL_CALCULATOR,
                               0, AUDIO_VOL_DOWN, AUDIO_VOL_UP, AUDIO_MUTE};
    for (unsigned i = 0; i < 8; ++i) {
        key(0, 7+i, true);
        assert(consumer == usages[i]);
        key(0, 7+i, false);
        assert(!consumer);
    }
    assert(user_settings.led_effect == FX_HORIZONTAL);
    key(0, 13, true); // F11
    assert(consumer == AUDIO_VOL_UP);
    key(5, 9, false);
    key(0, 13, false);
    assert(!consumer);
    key(5, 9, true);
    tap(2, 16); // End
    key(5, 9, false);
    key(0, 14, true);
    assert(consumer == AUDIO_MUTE);
    key(0, 14, false);
    assert(!consumer);
    key(5, 9, true);
    tap(2, 16);
    tap(1, 17); // PgUp
    assert(user_settings.led_brightness == 1);
    tap(1, 4); // 4: solid, not maximum brightness
    assert(user_settings.led_effect == FX_SOLID && user_settings.led_brightness == 1);
    tap(2, 17);
    assert(!user_settings.led_brightness);
    key(5, 9, false);
    check_profiles();
    check_lock_lamps();
    check_lights();
    puts("Zero X51: scan, lights, Fn, locks, CM1-3, presets and reset OK");
}
