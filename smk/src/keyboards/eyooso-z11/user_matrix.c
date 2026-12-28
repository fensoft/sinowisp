#include "kbdef.h"
#include "gpio.h"
#include "user_matrix.h"

#define KB_C_P1_MASK (uint8_t)(KB_C0_P1_4 | KB_C1_P1_5)
#define KB_C_P2_MASK (uint8_t)(KB_C2_P2_0 | KB_C3_P2_1 | KB_C4_P2_2 | KB_C5_P2_3 | KB_C6_P2_4 | KB_C7_P2_5)
#define KB_C_P3_MASK (uint8_t)(KB_C8_P3_0 | KB_C9_P3_1 | KB_C10_P3_2 | KB_C11_P3_3 | KB_C12_P3_4 | KB_C13_P3_5)

#ifdef APAYADO_K61
// Stock 559B/55B4: float unselected columns while sampling, then
// restore the output drivers for the multiplexed PWM rows.
void user_matrix_sinks_off(void)
{
    GPIO_HIGH(6, 0x3e);
    GPIO_INPUT(1, KB_C_P1_MASK);
    GPIO_INPUT(2, KB_C_P2_MASK);
    GPIO_INPUT(3, KB_C_P3_MASK);
}

void user_matrix_scan_post(void)
{
    GPIO_OUTPUT(1, KB_C_P1_MASK);
    GPIO_OUTPUT(2, KB_C_P2_MASK);
    GPIO_OUTPUT(3, KB_C_P3_MASK);
}

static void column_output(uint8_t col, bool enabled)
{
    uint8_t mask = 1u << ((col + 4) % 6);
    if (col < 2) {
        if (enabled) GPIO_OUTPUT(1, mask);
        else GPIO_INPUT(1, mask);
    } else if (col < 8) {
        if (enabled) GPIO_OUTPUT(2, mask);
        else GPIO_INPUT(2, mask);
    } else {
        if (enabled) GPIO_OUTPUT(3, mask);
        else GPIO_INPUT(3, mask);
    }
}
#endif

void user_matrix_cols_deselect_all(void)
{
    GPIO_HIGH(1, KB_C_P1_MASK);
    GPIO_HIGH(2, KB_C_P2_MASK);
    GPIO_HIGH(3, KB_C_P3_MASK);
}

void user_matrix_col_select(uint8_t col)
{
#ifdef APAYADO_K61
    column_output(col, true);
#endif
    switch (col) {
        case 0:
            KB_C0 = 0;
            break;
        case 1:
            KB_C1 = 0;
            break;
        case 2:
            KB_C2 = 0;
            break;
        case 3:
            KB_C3 = 0;
            break;
        case 4:
            KB_C4 = 0;
            break;
        case 5:
            KB_C5 = 0;
            break;
        case 6:
            KB_C6 = 0;
            break;
        case 7:
            KB_C7 = 0;
            break;
        case 8:
            KB_C8 = 0;
            break;
        case 9:
            KB_C9 = 0;
            break;
        case 10:
            KB_C10 = 0;
            break;
        case 11:
            KB_C11 = 0;
            break;
        case 12:
            KB_C12 = 0;
            break;
        case 13:
            KB_C13 = 0;
            break;
    }
}

void user_matrix_col_deselect(uint8_t col)
{
    switch (col) {
        case 0:
            KB_C0 = 1;
            break;
        case 1:
            KB_C1 = 1;
            break;
        case 2:
            KB_C2 = 1;
            break;
        case 3:
            KB_C3 = 1;
            break;
        case 4:
            KB_C4 = 1;
            break;
        case 5:
            KB_C5 = 1;
            break;
        case 6:
            KB_C6 = 1;
            break;
        case 7:
            KB_C7 = 1;
            break;
        case 8:
            KB_C8 = 1;
            break;
        case 9:
            KB_C9 = 1;
            break;
        case 10:
            KB_C10 = 1;
            break;
        case 11:
            KB_C11 = 1;
            break;
        case 12:
            KB_C12 = 1;
            break;
        case 13:
            KB_C13 = 1;
            break;
    }
#ifdef APAYADO_K61
    column_output(col, false);
#endif
}

uint8_t user_matrix_read_rows(void)
{
    return (uint8_t)(((P7 >> 1) & 0x07) | (P5 & 0x18) | 0xE0);
}
