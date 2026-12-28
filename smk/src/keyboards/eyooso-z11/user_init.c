#include "kbdef.h"
#include "user_init.h"
#include "pwm.h"
#include "gpio.h"

#ifdef APAYADO_K61
#    define INIT_COLUMN(n) SET_PWM_DUTY(LED_PWM_C##n, LED_START(n), LED_START(n))
#else
#    define INIT_COLUMN(n) SET_PWM_DUTY(LED_PWM_C##n, LED_START(n), 0)
#endif

#define PWM_PERDH_INIT ((uint8_t)(PWM_PERD >> 8))
#define PWM_PERDL_INIT ((uint8_t)(PWM_PERD))

void user_gpio_init();
void user_pwm_init();

void user_init()
{
    user_gpio_init();
    user_pwm_init();

    IEN1 |= _EPWM0;
}

void user_gpio_init()
{
    DRVCON = DRVCON_UNLOCK_P1;
    P1DRV  = COLUMN_DRIVE;

    DRVCON = DRVCON_UNLOCK_P2;
    P2DRV  = COLUMN_DRIVE;

    DRVCON = DRVCON_UNLOCK_P3;
    P3DRV  = COLUMN_DRIVE;

    DRVCON = DRVCON_LOCK;

#ifdef LED_CAPS
    GPIO_DIR_WRITE(0, (uint8_t)(LED_CAPS_P0_3));
#endif
    GPIO_DIR_WRITE(1, (uint8_t)(KB_C0_P1_4 | KB_C1_P1_5));
    GPIO_DIR_WRITE(2, (uint8_t)(KB_C2_P2_0 | KB_C3_P2_1 | KB_C4_P2_2 | KB_C5_P2_3 | KB_C6_P2_4 | KB_C7_P2_5));
    GPIO_DIR_WRITE(3, (uint8_t)(KB_C8_P3_0 | KB_C9_P3_1 | KB_C10_P3_2 | KB_C11_P3_3 | KB_C12_P3_4 | KB_C13_P3_5));
    GPIO_DIR_WRITE(6, (uint8_t)(LED_R0_P6_1 | LED_R1_P6_2 | LED_R2_P6_3 | LED_R3_P6_4 | LED_R4_P6_5));

    GPIO_PULLUP_WRITE(5, (uint8_t)(KB_R3_P5_3 | KB_R4_P5_4));
    GPIO_PULLUP_WRITE(7, (uint8_t)(KB_R0_P7_1 | KB_R1_P7_2 | KB_R2_P7_3));

#ifdef LED_CAPS
    GPIO_WRITE(0, LED_CAPS_P0_3);
#endif
    GPIO_WRITE(6, LED_R0_P6_1 | LED_R1_P6_2 | LED_R2_P6_3 | LED_R3_P6_4 | LED_R4_P6_5);
}

void user_pwm_init()
{
    PWM0PERDH = PWM_PERDH_INIT;
    PWM0PERDL = PWM_PERDL_INIT;

    PWM1PERDH = PWM_PERDH_INIT;
    PWM1PERDL = PWM_PERDL_INIT;

    PWM2PERDH = PWM_PERDH_INIT;
    PWM2PERDL = PWM_PERDL_INIT;

    INIT_COLUMN(0);
    INIT_COLUMN(1);
    INIT_COLUMN(2);
    INIT_COLUMN(3);
    INIT_COLUMN(4);
    INIT_COLUMN(5);
    INIT_COLUMN(6);
    INIT_COLUMN(7);
    INIT_COLUMN(8);
    INIT_COLUMN(9);
    INIT_COLUMN(10);
    INIT_COLUMN(11);
    INIT_COLUMN(12);
    INIT_COLUMN(13);
}
