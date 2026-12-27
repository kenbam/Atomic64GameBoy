// For the console: a game with its picture, the times per frame and a sum of every 60th picture to compare with the emulator.
#include "console.h"
#include "picture.h"

static uint8_t pad(int f) {
    if (f < 900) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
int main(void) {
    uint32_t *r = console_begin(); dfs_init(DFS_DEFAULT_LOCATION);
    int size = 0; uint8_t *rom = asset_load("rom:/game.gb", &size);
    static cpu_t cpu; static mem_t mem __attribute__((aligned(16)));
    if (gb_start(&cpu, &mem, rom, size)) {
        picture_init();
        uint64_t all = 0, waits = 0; int left = 144 * 114;
        for (int f = 0; f < 2400; f++) {
            gb_pad(&mem, pad(f)); uint32_t was = gPictureWait, t = TICKS_READ();
            left += GB_FRAME - (int)cpu_run(&cpu, &mem, left, 0);
            t = TICKS_READ() - t; cpu_wrap(&cpu);
            if (f >= 1200) { all += t; waits += gPictureWait - was; if (t > r[1]) r[1] = t; }
            if (f % 60 != 59) continue;
            picture_t p = picture_last(); uint32_t sum = p.number + p.blank;
            if (p.pixels) for (int i = 0; i < GB_WIDTH * GB_HEIGHT; i++) sum = sum * 31 + p.pixels[i];
            r[8 + f / 60] = sum;
        }
        r[0] = all / 1200; r[2] = waits / 1200; r[3] = picture_time(&mem); r[4] = gPictureBatches / 2400;
    }
    debugf("PLAY ticks %lu worst %lu waiting %lu rsp %lu lists %lu\n", r[0], r[1], r[2], r[3], r[4]);
    for (int i = 0; i < 40; i++) debugf("PLAY sum %d %08lx\n", i, r[8 + i]);
    console_end(2400);
}
