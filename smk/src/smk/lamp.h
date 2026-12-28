#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __SDCC
#include "kbdef.h"
#elif !defined(MATRIX_COLS)
// Standalone host tests without a board header use the CIY X77 geometry.
#define MATRIX_ROWS 6
#define MATRIX_COLS 18
#endif

enum { LA_ARRAY=8, LA_SELECT, LA_INFO, LA_MULTI, LA_RANGE, LA_CONTROL };
extern volatile bool lamp_host;
extern volatile bool lamp_pending;
void lamp_publish(void);
extern volatile uint8_t lamp_rgb[MATRIX_ROWS][MATRIX_COLS][3];
extern uint8_t lamp_buf[51];
void lamp_reset(void);
#if defined(LAMP_SCAN_BLANK) || !defined(__SDCC)
void lamp_blank_scan(void);
#else
#define lamp_blank_scan() ((void)0)
#define LAMP_NO_BLANK 1
#endif
uint8_t lamp_get(uint8_t id);
bool lamp_begin(uint8_t id, uint16_t length);
int8_t lamp_chunk(const volatile uint8_t *packet, uint8_t size);
