// One instruction at a time, for tools that look for the first difference to another emulator.
// Prints a sum over the program counters every EVERY instructions, and all registers from FIRST on. Needs COUNT=3.
#include <libdragon.h>
#include "picture.h"
extern uint32_t gPhase3Extra; extern uint8_t gSpriteDots[];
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
    gb_pad(&cpu, &mem, pad(0));
    while (n < LAST) {
        cpu_t was = cpu; uint32_t before = gInstructions; int ly = REG(&mem, 0xFF44);
        cpu_run(&cpu, &mem, 1, 0);
        if (gInstructions != before) {
#ifdef ONLY_LINES        // Only where LY, LCDC bit 7 or the speed changed, as in the reference with LINES set
            static uint32_t key; uint32_t k = ly << 8 | (REG(&mem, 0xFF40) & 0x80) | REG(&mem, 0xFF4D) >> 7;
            if (k != key && n >= FIRST && n < FIRST + SHOW + 0u) debugf("L %lu %04x ly %02x lcd %lu fast %lu cycle %lu\n", n, was.pc, ly, k >> 7 & 1, k & 1, was.cycles);
            key = k;
            n++;
#else
            if (n >= FIRST && n < FIRST + SHOW + 0u) debugf("T %lu %04x %02x%02x %02x%02x %02x%02x %02x%02x %04x ly %02x cycle %lu\n", n, was.pc, was.a, was.f, was.b, was.c, was.d, was.e, was.h, was.l, was.sp, ly, was.cycles);
#if PICTURE && defined STATE_AT      // What the length of phase 3 depends on, like the reference
            if (n >= STATE_AT - 60u && n <= STATE_AT) debugf("PHASE %lu ly %d extra %lu sprites %d scroll %02x window %02x %02x lcdc %02x next %lx stat %02x\n", n, ly, gPhase3Extra, gSpriteDots[ly % 144], REG(&mem, 0xFF43), REG(&mem, 0xFF4A), REG(&mem, 0xFF4B), REG(&mem, 0xFF40), cpu.next_screen, REG(&mem, 0xFF41));
            if (n == STATE_AT) { debugf("OAM"); for (int i = 0; i < 160; i += 4) if (mem.oam[i]) debugf(" %d,%d", mem.oam[i], mem.oam[i + 1]); debugf("\n"); }
#endif
            sum = sum * 31 + was.pc; n++;
            if (n % EVERY == 0) debugf("S %lu %08lx\n", n, sum);
#endif
        }
        if (cpu.unscaled >= end) { gb_pad(&cpu, &mem, pad(++f)); end += GB_FRAME; }
        cpu_wrap(&cpu);
    }
    debugf("TRACE end BENCH\n");
    while (1) {}
}
