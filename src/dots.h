// Dots that the sprites add to each line, for games that look at STAT. tests/phase.c compares it with SameBoy.
#pragma once
#include <stdint.h>
#include <string.h>

// 6 for each of the first ten sprites. The picture also waits for the background tile below, up to 5 dots for each tile.
// A window has its own tiles. regs: FF40 to FF4B.
static inline void sprite_dots(const uint8_t *oam, const uint8_t *regs, uint8_t *lines) {
    enum { LINES = 144, TILES = 48, WINDOW = 24 };
    static uint8_t waits[LINES + 16][TILES], dots[LINES + 16], count[LINES + 16];
    memset(waits, 0, sizeof waits); memset(dots, 0, sizeof dots); memset(count, 0, sizeof count);
    int height = regs[0] & 4 ? 16 : 8, scroll = regs[3] & 7, wx = regs[11], wy = regs[0] & 0x20 && wx < 167 ? regs[10] + 16 : LINES + 16;
    for (int i = 0; i < 160; i += 4) {
        int y = oam[i], x = oam[i + 1];
        if (y <= 16 - height || y >= LINES + 16) continue;
        int place = x + scroll, wait = 5 - (place & 7), window = x - wx - 1, window_wait = 5 - (window & 7);
        for (int l = y; l < y + height; l++) if (l < LINES + 16 && count[l] < 10) {
            count[l]++;
            if (x >= 168) continue;
            bool in = l >= wy && window >= 0; uint8_t *w = &waits[l][in ? WINDOW + (window >> 3) : place >> 3]; int now = x == 0 ? 5 : in ? window_wait : wait;
            dots[l] += 6; if (now > *w) { dots[l] += now - *w; *w = now; }
        }
    }
    memcpy(lines, dots + 16, LINES);
}
