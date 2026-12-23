#include "lamp.h"
#include <string.h>
#ifdef __SDCC
#include "layout.h"
#else
extern const uint16_t keymaps[][MATRIX_ROWS][MATRIX_COLS];
#endif

#ifdef LAMP_CELLS_HEADER
#include LAMP_CELLS_HEADER
#else
// Row-major ANSI layout, excluding unwired matrix intersections.
static const uint8_t cells[] = {
    0,2,3,4,5,7,8,9,10,11,12,13,14,15,16,17,
    18,19,20,21,22,23,24,25,26,27,28,29,30,32,33,34,35,
    36,37,38,39,40,41,42,43,44,45,46,47,48,49,51,52,53,
    54,55,56,57,58,59,60,61,62,63,64,65,67,
    72,73,74,75,76,77,78,79,80,81,82,85,88,
    90,91,92,95,98,99,100,102,105,106,107
};
#endif
#define COUNT sizeof(cells)
volatile bool lamp_host;
volatile bool lamp_pending;
volatile uint8_t lamp_rgb[MATRIX_ROWS][MATRIX_COLS][3];
static uint8_t staged[MATRIX_ROWS][MATRIX_COLS][3];
uint8_t lamp_buf[51];
static uint8_t selected, expected, remaining, offset;

void lamp_reset(void)
{
    lamp_host = false;
    lamp_pending = false;
    selected = remaining = 0;
}

static void field(uint8_t pos, uint32_t value)
{
    for (uint8_t i=0; i<4; ++i) {
        lamp_buf[pos++] = (uint8_t)value;
        value >>= 8;
    }
}

uint8_t lamp_get(uint8_t id)
{
    memset(lamp_buf, 0, sizeof lamp_buf);
    lamp_buf[0] = id;
    switch (id) {
    case LA_ARRAY:
        lamp_buf[1] = COUNT;
        field(3,MATRIX_COLS*20000UL); field(7,MATRIX_ROWS*20000UL); field(11,20000);
        field(15,1); field(19,20000);
        return 23;
    case LA_SELECT:
        lamp_buf[1] = selected;
        return 3;
    case LA_INFO: {
        uint8_t cell = cells[selected], row = cell/MATRIX_COLS, col = cell%MATRIX_COLS;
        uint16_t key = keymaps[0][row][col];
        lamp_buf[1] = selected;
        field(3,9500UL + col*19000UL);
        field(7,9500UL + row*19000UL);
        field(11,10000); field(15,20000); field(19,1);
        memset(lamp_buf+23,255,4);
        lamp_buf[27] = 1;
        lamp_buf[28] = key <= 0xe7 ? (uint8_t)key : 0;
        if (++selected == COUNT) selected = 0;
        return 29;
    }
    case LA_CONTROL:
        lamp_buf[1] = !lamp_host;
        return 2;
    default: return 0;
    }
}

bool lamp_begin(uint8_t id, uint16_t length)
{
    remaining = 0;
    if (!((id == LA_SELECT && length == 3) || (id == LA_MULTI && length == 51) ||
          (id == LA_RANGE && length == 10) || (id == LA_CONTROL && length == 2)))
        return false;
    expected = id;
    remaining = (uint8_t)length;
    offset = 0;
    return true;
}

// Main loop only, with the USB interrupt masked but Timer2 still scanning.
void lamp_publish(void)
{
    if (!lamp_pending) return;
    volatile uint8_t *dst = (volatile uint8_t *)lamp_rgb;
    const uint8_t *src = (const uint8_t *)staged;
    for (uint16_t i=0; i<sizeof staged; ++i) dst[i] = src[i];
    lamp_pending = false;
}

static void colour(uint8_t index, uint8_t pos)
{
    uint8_t cell = cells[index];
    for (uint8_t k=0; k<3; ++k)
        staged[cell/MATRIX_COLS][cell%MATRIX_COLS][k] =
            ((uint16_t)lamp_buf[pos+k] * lamp_buf[pos+3]) / 255u;
}

static bool apply_report(void)
{
    uint8_t *p = lamp_buf;
    if (p[0] != expected) return false;
    if (expected == LA_SELECT) {
        if (p[2] || p[1] >= COUNT) return false;
        selected = p[1];
        return true;
    }
    if (expected == LA_CONTROL) {
        if (p[1] > 1) return false;
        if (p[1] || !lamp_host) lamp_pending = false;
        if (!p[1] && !lamp_host) {
            lamp_blank_scan();
            memset(staged,0,sizeof staged);
            memset((void *)lamp_rgb,0,sizeof lamp_rgb);
        }
        lamp_host = !p[1];
        return true;
    }
    if (!lamp_host) return false;
    // Back-to-back reports may arrive before the main loop runs. Preserve
    // the completed frame before staging any part of the next one.
    if (lamp_pending) {
        lamp_blank_scan();
        memcpy((void *)lamp_rgb,staged,sizeof staged);
        lamp_pending = false;
    }
    uint8_t flags;
    if (expected == LA_MULTI) {
        flags = p[2];
        if (p[1] > 8 || flags > 1) return false;
#ifndef LAMP_NO_BLANK
        bool slow = false;
#endif
        for (uint8_t i=0; i<p[1]; ++i) {
            if (p[4+2*i] || p[3+2*i] >= COUNT) return false;
#ifndef LAMP_NO_BLANK
            if (p[22+4*i] != 255) slow = true;
#endif
        }
        // Nexus sends full intensity. Stage those packets without 24 software
        // divisions or cutting a scan slot short for each group of eight.
#ifndef LAMP_NO_BLANK
        if (slow) lamp_blank_scan();
#endif
        for (uint8_t i=0; i<p[1]; ++i) {
            uint8_t id = p[3+2*i], pos = 19+4*i;
            if (p[pos+3] == 255) {
                uint8_t *dest = (uint8_t *)staged + (uint16_t)cells[id]*3;
                dest[0] = p[pos];
                dest[1] = p[pos+1];
                dest[2] = p[pos+2];
            } else colour(id,pos);
        }
    } else {
        flags = p[1];
        if (flags > 1 || p[3] || p[5] || p[2] > p[4] || p[4] >= COUNT) return false;
        // Scale once, not 87 times inside the USB interrupt.
        lamp_blank_scan();
        colour(p[2],6);
        uint8_t first = cells[p[2]];
        const uint8_t *rgb = staged[first/MATRIX_COLS][first%MATRIX_COLS];
        for (uint8_t i=p[2]+1; i<=p[4]; ++i) {
            uint8_t cell = cells[i];
            uint8_t *dest = staged[cell/MATRIX_COLS][cell%MATRIX_COLS];
            for (uint8_t k=0; k<3; ++k) dest[k] = rgb[k];
        }
    }
    if (flags && expected == LA_MULTI) lamp_pending = true;
    else if (flags) memcpy((void *)lamp_rgb,staged,sizeof staged);
    return true;
}

// EP0 is eight bytes. No change until the entire report is validated.
int8_t lamp_chunk(const volatile uint8_t *packet, uint8_t size)
{
    if (!remaining || size != (remaining > 8 ? 8 : remaining)) {
        remaining = 0;
        return -1;
    }
    remaining -= size;
    while (size--) lamp_buf[offset++] = *packet++;
    if (remaining) return 0;
    return apply_report() ? 1 : -1;
}
