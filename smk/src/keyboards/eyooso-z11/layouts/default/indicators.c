#include "indicators.h"
#include "sh68f90.h"
#include "kbdef.h"
#ifdef SMK_LAMPARRAY
#include "lamp.h"
#define HOST_LIGHTS lamp_host
#else
#define HOST_LIGHTS 0
#endif
#include "gpio.h"
#include "pwm.h"
#include "settings.h"
#include "led_effect.h"
#include "user_led.h"

#define LED_ROWS MATRIX_ROWS
#define LED_COLS MATRIX_COLS

#ifdef APAYADO_K61
#    define LED_PHASE_SPEED (1u << user_settings.led_speed)
#else
#    define LED_PHASE_SPEED 4
#endif

#define SET_COLUMN(n) SET_PWM_DUTY_2(LED_PWM_C##n, LED_END(n, fb[n]))

#define LED_ALL_ROWS (uint8_t)(LED_R0_P6_1 | LED_R1_P6_2 | LED_R2_P6_3 | LED_R3_P6_4 | LED_R4_P6_5)

#include LED_GEOMETRY_HEADER
_Static_assert(LED_GEOMETRY_ROWS == LED_ROWS && LED_GEOMETRY_COLS == LED_COLS, "generated LED geometry size does not match the key matrix");

static uint8_t led_fb[LED_ROWS][LED_COLS];

static uint8_t led_row;
static uint8_t led_phase;
static uint8_t regen_row;
static uint8_t regen_col;

#ifdef APAYADO_K61
// One byte from the main loop, sampled at the beginning of a complete
// five-row frame. Timer2 alone owns the countdown and pulse phase.
static volatile uint8_t mode_request;
static uint8_t blink_groups, blink_frames, blink_phases;

void k61_show_mode(uint8_t mode)
{
    mode_request = 0x80 | mode; // distinguish mode 0 (cancel) from no request
}

static void mode_feedback_frame(void)
{
    if (mode_request) {
        blink_groups = mode_request & K61_BOTH;
        mode_request = 0;
        blink_phases = blink_groups ? 6 : 0;
        blink_frames = 50;
    } else if (blink_phases && !--blink_frames) {
        --blink_phases;
        blink_frames = 50;
    }
}

// Overlay at the PWM output only. Autonomous effects and LampArray frames
// keep updating under the three pulses, even with local brightness at zero.
static __xdata uint8_t *mode_feedback_row(__xdata uint8_t *src)
{
    static __xdata uint8_t pixels[LED_COLS];
    uint8_t first, last;
    if (led_row == 0 && (blink_groups & K61_F_KEYS)) {
        first = 1;
        last = 12;
    } else if (led_row >= 3 && (blink_groups & K61_ARROWS)) {
        first = led_row == 3 ? 10 : 8;
        last = 10;
    } else {
        return src;
    }
    uint8_t level = (blink_phases & 1) ? 0 : 255;
    for (uint8_t col = 0; col < LED_COLS; ++col)
        pixels[col] = col >= first && col <= last ? level : src[col];
    return pixels;
}
#endif

void        indicators_pwm_enable();
void        indicators_pwm_disable();
static void led_regen_one();
static void led_enable_row();
static void led_set_columns();

void indicators_start()
{
    led_row   = 0;
    led_phase = 0;
    regen_row = 0;
    regen_col = 0;

    user_settings.led_effect = FX_RADIAL;
#ifdef APAYADO_K61
    user_settings.led_brightness = 4;
    user_settings.led_speed = 2;
#endif
    settings_load();
#ifdef APAYADO_K61
    if (user_settings.led_brightness > 4) user_settings.led_brightness = 4;
    if (user_settings.led_speed > 4) user_settings.led_speed = 2;
#endif
    if (user_settings.led_effect > FX_OFF) {
        user_settings.led_effect = FX_RADIAL;
    }

    indicators_pwm_enable();
}

void indicators_next_effect()
{
    if (++user_settings.led_effect > FX_OFF) {
        user_settings.led_effect = 0;
    }

    settings_save();
}

void indicators_factory_reset()
{
    user_settings.led_effect = FX_RADIAL;
    settings_save();
}

void indicators_pre_update()
{
    GPIO_HIGH(6, LED_ALL_ROWS);

    indicators_pwm_disable();
}

bool indicators_update_step(keyboard_state_t *keyboard, uint8_t current_step)
{
    (void)current_step;

#ifdef APAYADO_K61
    // Stock cell 63 is Caps itself, not a separate P0.3 output.
    // Let the host control all 61 cells, including this one.
    led_regen_one();
    if (!HOST_LIGHTS && (keyboard->led_state & 2)) {
        led_fb[2][0] = user_settings.led_effect == FX_SOLID && user_settings.led_brightness ? 0 : 255;
    }
#else
    LED_CAPS = !(keyboard->led_state & (1 << 1));

    if (!HOST_LIGHTS && user_settings.led_effect >= FX_OFF) {
        return false;
    }

    led_regen_one();
#endif

    led_enable_row();
    led_set_columns();

    if (++led_row >= LED_ROWS) {
        led_row = 0;
    }

    return false;
}

void indicators_post_update()
{
    PWM00CON &= ~(1 << 5);

    indicators_pwm_enable();
}

static void led_regen_one()
{
    uint8_t v;
#ifdef SMK_LAMPARRAY
    if (lamp_host) {
        const volatile uint8_t *rgb = lamp_rgb[regen_row][regen_col];
        uint8_t peak = rgb[0] > rgb[1] ? rgb[0] : rgb[1];
        led_fb[regen_row][regen_col] = peak > rgb[2] ? peak : rgb[2];
    } else
#endif
    if (led_effect_mono((led_effect_t)user_settings.led_effect, regen_row, regen_col, led_phase, &v)) {
#ifdef APAYADO_K61
        v = (uint8_t)(((uint16_t)v * user_settings.led_brightness) >> 2);
#endif
        led_fb[regen_row][regen_col] = v;
#ifdef APAYADO_K61
    } else {
        led_fb[regen_row][regen_col] = 0;
#endif
    }

    if (++regen_col >= LED_COLS) {
        regen_col = 0;
        if (++regen_row >= LED_ROWS) {
            regen_row = 0;
            led_phase = (uint8_t)(led_phase + LED_PHASE_SPEED);
        }
    }
}

static void led_enable_row()
{
    switch (led_row) {
        case 0:
            LED_R0 = 0;
            break;
        case 1:
            LED_R1 = 0;
            break;
        case 2:
            LED_R2 = 0;
            break;
        case 3:
            LED_R3 = 0;
            break;
        case 4:
            LED_R4 = 0;
            break;
    }
}

static void led_set_columns()
{
    __xdata uint8_t *fb = led_fb[led_row];
#ifdef APAYADO_K61
    if (!led_row) mode_feedback_frame();
    if (blink_phases) fb = mode_feedback_row(fb);
#endif

    SET_COLUMN(0);
    SET_COLUMN(1);
    SET_COLUMN(2);
    SET_COLUMN(3);
    SET_COLUMN(4);
    SET_COLUMN(5);
    SET_COLUMN(6);
    SET_COLUMN(7);
    SET_COLUMN(8);
    SET_COLUMN(9);
    SET_COLUMN(10);
    SET_COLUMN(11);
    SET_COLUMN(12);
    SET_COLUMN(13);
}

void indicators_pwm_enable()
{
    // TODO: try abstracting individual banks away
    PWM00CON = (uint8_t)(PWM_MODE_ENABLE | PWM_INT_ENABLE | PWM_SS | PWM_CLK_DIV_4);
    PWM01CON = PWM_SS;
    PWM02CON = PWM_SS;
    PWM03CON = PWM_SS;
    PWM04CON = PWM_SS;
    PWM05CON = PWM_SS;

    PWM10CON = (uint8_t)(PWM_MODE_ENABLE | PWM_SS | PWM_CLK_DIV_4);
    PWM11CON = PWM_SS;
    PWM12CON = PWM_SS;
    PWM13CON = PWM_SS;
    PWM14CON = PWM_SS;
    PWM15CON = PWM_SS;

    PWM20CON = (uint8_t)(PWM_MODE_ENABLE | PWM_SS | PWM_CLK_DIV_4);
    PWM24CON = PWM_SS;
    PWM25CON = PWM_SS;
}

void indicators_pwm_disable()
{
    // TODO: try abstracting individual banks away
    PWM00CON = PWM_CON_PARKED;
    PWM01CON = PWM_CON_OFF;
    PWM02CON = PWM_CON_OFF;
    PWM03CON = PWM_CON_OFF;
    PWM04CON = PWM_CON_OFF;
    PWM05CON = PWM_CON_OFF;

    PWM10CON = PWM_CON_PARKED;
    PWM11CON = PWM_CON_OFF;
    PWM12CON = PWM_CON_OFF;
    PWM13CON = PWM_CON_OFF;
    PWM14CON = PWM_CON_OFF;
    PWM15CON = PWM_CON_OFF;

    PWM20CON = PWM_CON_PARKED;
    PWM24CON = PWM_CON_OFF;
    PWM25CON = PWM_CON_OFF;
}
