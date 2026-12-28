#include "clock.h"
#include "sh68f90.h"
#include "delay.h"
#include "watchdog.h"

void clock_init()
{
    CLKCON = _HFON;
#ifdef SH68F903A
    // REV_2001 startup at 001E waits before both clock changes. Do not
    // depend on the SH68F90 PLL status bit on this part.
    delay_us(10);
    PLLCON = _PLLON;
    delay_us(1000);
    PLLCON = _PLLON | _PLLFS;
    CLKCON = _HFON | _FS;
#else
    PLLCON = _PLLON;

    while (!(PLLCON & _PLLSTA)) {
        watchdog_kick();
    }

    PLLCON |= _PLLFS;
    CLKCON |= _FS;
#endif
}

static void hf_oscillator_settle(void)
{
    for (uint8_t i = 0; i < 200; i++) {
        // clang-format off
        __asm
            nop
        __endasm;
        // clang-format on
    }
}

void clock_wake_restart()
{
    // PLLSTA trips before a cold-started oscillator is USB-stable; settle by delay instead.
    __critical
    {
        CLKCON |= _HFON;
        PLLCON |= _PLLON;
        watchdog_kick();

        hf_oscillator_settle();

        PLLCON = _PLLFS | _PLLON;
        CLKCON = _FS | _HFON;
        watchdog_kick();
    }
}
