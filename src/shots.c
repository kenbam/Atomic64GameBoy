// Prints every 60th picture, for tools that compare it with another emulator. EVERY and LAST can be set at build time.
#include <libdragon.h>
#include "picture.h"

#ifndef LAST
#define LAST 2400
#endif
#ifndef EVERY
#define EVERY 60
#endif
static uint8_t pad(int f) {
    if (f < 900) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
// The shade of a color number in this line, 0 to 3
static int shade(const line_t *l, int n) {
    if (n >= 64) return 0;
    return (n < 32 ? l->bgp : n < 36 ? l->obp0 : l->obp1) >> (n & 3) * 2 & 3;
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION);
    int size = 0; uint8_t *rom = asset_load("rom:/game.gb", &size);
    static cpu_t cpu; static mem_t mem __attribute__((aligned(16)));
    if (!gb_start(&cpu, &mem, rom, size)) { debugf("BENCH not supported\n"); while (1) {} }
    picture_init();
    uint64_t all = 0; uint32_t worst = 0, busy = 0, n = 0; int left = 144 * 114;
    for (int f = 0; f < LAST; f++) {
        gb_pad(&mem, pad(f));
        uint32_t t = TICKS_READ(), was = gPictureWait;
        left -= cpu_run(&cpu, &mem, left, 0); left += GB_FRAME;
        t = TICKS_READ() - t; cpu_wrap(&cpu);
        if (f >= LAST / 2) { all += t; n++; busy += gPictureWait - was; if (t > worst) worst = t; }
        if (f % EVERY != EVERY - 1) continue;
        picture_t p = picture_last(); bool on = REG(&mem, 0xFF40) & 0x80;
        debugf("SHOT %d %lu %d\n", f, p.number, on);
        if (!p.pixels) continue;
        static char text[641];
        static const char hex[] = "0123456789abcdef";
        for (int y = 0; y < 144; y++) {
            static uint8_t white[160] = { [0 ... 159] = 64 };
            const uint8_t *q = p.blank ? white : p.pixels + y * 160; char *t = text;
            for (int x = 0; x < 160; x += 2) {
                if (!mem.color_game) { *t++ = hex[shade(&p.lines[y], q[x]) << 2 | shade(&p.lines[y], q[x + 1])]; continue; }
                for (int i = x; i < x + 2; i++) {       // Four digits of 15-bit color
                    int c = q[i] >= 64 ? 0x7FFF : __builtin_bswap16(mem.colors[q[i]]);
                    for (int d = 12; d >= 0; d -= 4) *t++ = hex[c >> d & 15];
                }
            }
            *t = 0; debugf("ROW %s\n", text);
        }
    }
    debugf("BENCH picture us %lu worst %lu waiting %lu lists %lu\n", (uint32_t)(TICKS_TO_US(all) / n), (uint32_t)TICKS_TO_US(worst), (uint32_t)TICKS_TO_US(busy) / n, gPictureBatches / LAST);
    uint32_t t = TICKS_READ();
    for (int i = 0; i < 100; i++) picture_sprites(&mem);
    debugf("BENCH counting sprites us %lu, STAT read %d\n", (uint32_t)TICKS_TO_US(TICKS_READ() - t) / 100, gStatReads != 0);
    debugf("BENCH rsp us %lu\n", (uint32_t)TICKS_TO_US(picture_time(&mem)));
    while (1) {}
}
