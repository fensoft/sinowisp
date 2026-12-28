// Real K61 key handling, PWM and LampArray with memory-backed GPIO.
#include <assert.h>
#include <stdio.h>
#include "matrix.h"
#include "kb.h"
#include "kb.c"
#include "user_init.c"
#include "user_matrix.c"
#define LED_GEOMETRY_HEADER "apayado-k61_default_led_geometry.h"
#include "layouts/default/indicators.c"
#define LAMP_CELLS_HEADER "apayado-k61_default_lamp_cells.h"
#include "lamp.c"

extern uint8_t matrix[MATRIX_COLS];
extern volatile bool matrix_updated;
volatile keyboard_state_t keyboard_state;
keymap_config_t keymap_config;
user_settings_t user_settings;
static uint16_t consumer;
static unsigned saves;
void settings_save(void) { ++saves; }
void settings_mark_dirty(void) { ++saves; }
bool settings_load(void) { return false; }
void host_consumer_send(uint16_t usage) { consumer = usage; }
void host_system_send(uint16_t usage) { (void)usage; assert(0); }
void host_keyboard_send(report_keyboard_t *report) { (void)report; }
bool host_nkro_active(void) { return keymap_config.nkro; }
void host_nkro_send(report_nkro_t *report) { assert(report->report_id == REPORT_ID_NKRO); }
void lamp_blank_scan(void) {}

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

static void next_mode(void)
{
    key(4, 13, true);
    key(1, 0, true);
    assert(!is_key_pressed(&keyboard_report, KC_TAB));
    key(4, 13, false);
    key(1, 0, false);
}

static void check_modes(void)
{
    const uint8_t arrows[] = {KC_UP, KC_LEFT, KC_DOWN, KC_RIGHT};
    const uint8_t normal[] = {KC_SLSH, KC_RALT, KC_APP, KC_RCTL};
    unsigned before = saves;
    for (unsigned mode = 0; mode < 4; ++mode) {
        key(1, 0, true);
        assert(is_key_pressed(&keyboard_report, KC_TAB));
        key(1, 0, false);
        for (unsigned fn = 0; fn < 2; ++fn) {
            if (fn) key(4, 13, true);
            for (unsigned col = 1; col <= 12; ++col) {
                uint8_t base = col <= 10 ? KC_1 + col - 1 : (col == 11 ? KC_MINS : KC_EQL);
                key(0, col, true);
                assert(is_key_pressed(&keyboard_report, ((mode & 1) ^ fn) ? KC_F1 + col - 1 : base));
                key(0, col, false);
            }
            for (unsigned i = 0; i < 4; ++i) {
                unsigned row = i ? 4 : 3, col = i ? 7+i : 10;
                uint8_t usage = ((mode >> 1) ^ fn) ? arrows[i] : normal[i];
                key(row, col, true);
                if (usage >= KC_LCTL) assert(get_mods() == (1u << (usage - KC_LCTL)));
                else assert(is_key_pressed(&keyboard_report, usage));
                key(row, col, false);
                assert(!get_mods());
            }
            if (fn) key(4, 13, false);
        }
        next_mode();
    }
    key(0, 1, true);
    next_mode();
    key(0, 1, false);
    assert(!is_key_pressed(&keyboard_report, KC_1));
    next_mode();
    next_mode();
    next_mode();
    assert(saves == before);
}

// Read the actual PWM output, not the underlying lamp framebuffer.
#define LEVEL(channel, col) ((((channel##DUTY2H << 8) | channel##DUTY2L) - LED_START(col)) / 4)
static void check_feedback(void)
{
    keyboard_state_t board = {0};
    lamp_host = true;
    memset((void *)lamp_rgb, 77, sizeof lamp_rgb);
    memset(led_fb, 77, sizeof led_fb);
    for (unsigned mode = 1; mode <= 4; ++mode) {
        next_mode();
        unsigned pulses = 0, last = 0;
        for (unsigned frame = 0; frame < (mode == 3 ? 400u : 10u); ++frame) {
            unsigned level = 77;
            for (unsigned row = 0; row < 5; ++row) {
                assert(led_row == row);
                indicators_update_step(&board, 0);
                assert(LEVEL(PWM24, 0) == 77 && LEVEL(PWM05, 13) == 77);
                if (!row) {
                    level = LEVEL(PWM25, 1);
                    assert(level == LEVEL(PWM04, 12));
                    if (!(mode & 1)) assert(level == 77);
                    if (!frame && (mode & 1)) assert(level == 255);
                    if (level == 255 && last != 255) ++pulses;
                    last = level;
                }
                if (row == 3 || row == 4) {
                    unsigned arrow = LEVEL(PWM02, 10);
                    if (!(mode & 2)) assert(arrow == 77);
                    if (!frame && (mode & 2)) assert(arrow == 255);
                    if (mode == 3) assert(arrow == level);
                    assert(LEVEL(PWM00, 8) == (row == 4 ? arrow : 77));
                    assert(LEVEL(PWM01, 9) == (row == 4 ? arrow : 77));
                }
            }
        }
        if (mode == 3) assert(pulses == 3 && last == 77);
    }
    lamp_host = false;
    user_settings.led_effect = FX_OFF;
    next_mode();
    indicators_update_step(&board, 0);
    assert(LEVEL(PWM25, 1) == 255);
    next_mode();
    next_mode();
    next_mode();
    for (unsigned i = 1; i < 75; ++i) indicators_update_step(&board, 0);
    assert(!led_fb[0][1] && !led_fb[4][8]);
}

int main(void)
{
    matrix_init();
    P0CR = 0;
    user_init();
    assert(!(P0CR & 8)); // No separate Z11 Caps output.
    assert(P1DRV == 2 && P2DRV == 2 && P3DRV == 2);
    assert(PWM0PERDH == 5 && PWM0PERDL == 0x73);
    assert(PWM24DUTY1L == 0x50 && PWM05DUTY1L == 0x6a);
    assert(PWM24DUTY2L == PWM24DUTY1L && PWM05DUTY2L == PWM05DUTY1L);
    user_matrix_sinks_off();
    for (unsigned col = 0; col < 14; ++col) {
        user_matrix_col_select(col);
        assert(P1CR == (col < 2 ? 16u << col : 0));
        assert(P2CR == (col >= 2 && col < 8 ? 1u << (col - 2) : 0));
        assert(P3CR == (col >= 8 ? 1u << (col - 8) : 0));
        user_matrix_col_deselect(col);
        assert(!(P1CR | P2CR | P3CR));
    }
    user_matrix_scan_post();
    assert(P1CR == 0x30 && P2CR == 0x3f && P3CR == 0x3f);
    for (unsigned i = 0; i < 32; ++i) {
        P7 = (i << 1) & 14;
        P5 = i & 24;
        assert(user_matrix_read_rows() == (i | 0xe0));
    }
    indicators_start();
    check_modes();
    // Fn is the final cell scanned, but must take precedence in one snapshot.
    matrix[13] = 16;
    key(0, 1, true);
    assert(keyboard_report.keys[0] == KC_F1);
    key(0, 1, false);
    key(3, 1, true);
    assert(consumer == 0xe9);
    key(4, 13, false);
    key(3, 1, false);
    assert(!consumer);
    key(4, 13, true);
    tap(4, 0);
    key(4, 13, false);
    key(4, 8, true);
    assert(keyboard_report.keys[0] == KC_LEFT);
    key(4, 8, false);
    key(4, 13, true);
    tap(4, 0);
    tap(0, 13);
    assert(user_settings.led_effect == FX_HORIZONTAL);
    tap(1, 11);
    assert(user_settings.led_brightness == 3);
    key(4, 13, false);
    assert(saves);
    key(4, 13, true);
    key(4, 5, true);
    key(4, 13, false);
    for (unsigned i = 0; i < 1600; ++i) user_matrix_scan_pre();
    kb_update();
    assert(user_settings.led_brightness == 3); // Releasing Fn cancels reset.
    key(4, 5, false);
    user_matrix_scan_pre();
    key(4, 13, true);
    key(4, 5, true);
    for (unsigned i = 0; i < 1600; ++i) user_matrix_scan_pre();
    kb_update();
    assert(user_settings.led_brightness == 4 && user_settings.led_effect == FX_RADIAL);
    key(4, 5, false);
    key(4, 13, false);
    keymap_config.nkro = 1;
    for (unsigned col = 1; col <= 10; ++col) key(0, col, true);
    for (unsigned col = 1; col <= 10; ++col)
        assert(is_key_pressed(&keyboard_report, KC_1 + col - 1));
    for (unsigned col = 1; col <= 10; ++col) key(0, col, false);
    for (unsigned i = 0; i < NKRO_REPORT_BITS; ++i) assert(!nkro_report.bits[i]);
    key(4, 13, true);
    tap(4, 1);
    key(4, 13, false);
    key(4, 1, true);
    assert(!nkro_report.mods);
    key(4, 1, false);
    key(4, 13, true);
    tap(4, 1);
    key(4, 13, false);
    key(4, 1, true);
    assert(nkro_report.mods == 8);
    key(4, 1, false);
    assert(!nkro_report.mods);
    assert(lamp_get(LA_ARRAY) == 23 && lamp_buf[1] == 61);
    keyboard_state_t board = {.led_state = 2};
    user_settings.led_effect = FX_OFF;
    const uint8_t host[] = {LA_CONTROL, 0}, local[] = {LA_CONTROL, 1};
    assert(lamp_begin(LA_CONTROL, 2) && lamp_chunk(host, 2) == 1);
    uint8_t multi[51] = {LA_MULTI, 2, 1, 60, 0, 28, 0};
    multi[21] = 192;
    multi[22] = multi[26] = 255;
    multi[24] = 87;
    assert(lamp_begin(LA_MULTI, 51));
    for (unsigned i = 0; i < 48; i += 8) assert(lamp_chunk(multi + i, 8) == 0);
    assert(lamp_chunk(multi + 48, 3) == 1);
    lamp_publish();
    for (unsigned i = 0; i < 70; ++i) {
        indicators_pre_update();
        indicators_update_step(&board, 0);
    }
    assert(led_fb[4][13] == 192 && led_fb[2][0] == 87);
    assert(PWM05DUTY2H == 3 && PWM05DUTY2L == 0x6a);
    assert(lamp_begin(LA_CONTROL, 2) && lamp_chunk(local, 2) == 1);
    for (unsigned i = 0; i < 70; ++i) indicators_update_step(&board, 0);
    assert(led_fb[4][13] == 0 && led_fb[2][0] != 0);
    check_feedback();
    puts("K61: GPIO, four Fn modes, PWM feedback, multimedia release, NKRO, locks, reset and LampArray OK");
}
