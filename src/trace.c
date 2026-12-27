// One instruction at a time, for tools that look for the first difference to another emulator.
// Prints a sum over the program counters every EVERY instructions, and all registers from FIRST on. Needs COUNT=1.
#include <libdragon.h>
#include "picture.h"
#ifndef FIRST
#define FIRST 0xFFFFFFFF
#endif
#ifndef SHOW
#define SHOW 400
#endif
#ifndef EVERY
#define EVERY 100000
#endif
#ifndef LAST
#define LAST 20000000
#endif

static uint8_t pad(int f) {
    if (f < 900) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION);
    int size = 0; uint8_t *rom = asset_load("rom:/game.gb", &size);
    static cpu_t cpu; static mem_t mem __attribute__((aligned(16)));
    if (!gb_start(&cpu, &mem, rom, size)) { debugf("TRACE not supported\n"); while (1) {} }
#if PICTURE
    picture_init();
#endif
    uint32_t n = 0, sum = 0; int f = 0; uint32_t end = 144 * 114;
    gb_pad(&mem, pad(0));
    while (n < LAST) {
        cpu_t was = cpu; uint32_t before = gInstructions; int ly = REG(&mem, 0xFF44);
        cpu_run(&cpu, &mem, 1, 0);
        if (gInstructions != before) {
            if (n >= FIRST && n < FIRST + SHOW + 0u) debugf("T %lu %04x %02x%02x %02x%02x %02x%02x %02x%02x %04x ly %02x cycle %lu\n", n, was.pc, was.a, was.f, was.b, was.c, was.d, was.e, was.h, was.l, was.sp, ly, was.cycles);
            sum = sum * 31 + was.pc; n++;
            if (n % EVERY == 0) debugf("S %lu %08lx\n", n, sum);
        }
        if (cpu.cycles >= end) { gb_pad(&mem, pad(++f)); end += GB_FRAME; }
        if (cpu.cycles >= 0x800000) { cpu_wrap(&cpu); end -= 0x800000; }
    }
    debugf("TRACE end BENCH\n");
    while (1) {}
}
