// One instruction at a time, for tools that look for the first difference to another emulator.
// Every EVERY instructions it prints a sum over all program counters so far, and one over the registers and cycles of this block. It prints all registers from FIRST on. Needs COUNT=3.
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
    uint32_t n = 0, sum = 0, all = 0, clock = 0; int f = 0; uint32_t end = 144 * 114;
    gb_pad(&cpu, &mem, pad(0));
    while (n < LAST) {
        cpu_t was = cpu; uint32_t before = gInstructions; int ly = REG(&mem, 0xFF44);
        cpu_run(&cpu, &mem, 1, 0);
        uint32_t began = clock; clock += cpu.cycles - was.cycles;
        if (gInstructions != before) {
#ifdef ONLY_LINES        // Only where LY, LCDC bit 7 or the speed changed, as in the reference with LINES set
            static uint32_t key; uint32_t k = ly << 8 | (REG(&mem, 0xFF40) & 0x80) | REG(&mem, 0xFF4D) >> 7;
            if (k != key && n >= FIRST && n < FIRST + SHOW + 0u) debugf("L %lu %04x ly %02x lcd %lu fast %lu cycle %lu\n", n, was.pc, ly, k >> 7 & 1, k & 1, was.cycles);
            key = k;
            n++;
#else
            if (n >= FIRST && n < FIRST + SHOW + 0u) debugf("T %lu %04x %02x%02x %02x%02x %02x%02x %02x%02x %04x ly %02x cycle %lu\n", n, was.pc, was.a, was.f, was.b, was.c, was.d, was.e, was.h, was.l, was.sp, ly, was.cycles);
#if PICTURE && defined STATE_AT      // What the length of phase 3 depends on, like the reference
            if (n >= STATE_AT - STATE_SPAN + 0u && n <= STATE_AT) debugf("PHASE %lu ly %d extra %lu sprites %d scroll %02x window %02x %02x lcdc %02x next %lx stat %02x requested %02x\n", n, ly, gPhase3Extra, gSpriteDots[ly % 144], REG(&mem, 0xFF43), REG(&mem, 0xFF4A), REG(&mem, 0xFF4B), REG(&mem, 0xFF40), cpu.next_screen, REG(&mem, 0xFF41), REG(&mem, 0xFF0F));
            if (n == STATE_AT) { debugf("OAM"); for (int i = 0; i < 160; i += 4) if (mem.oam[i]) debugf(" %d,%d", mem.oam[i], mem.oam[i + 1]); debugf("\n"); }
#endif
#ifdef INTERRUPTS       // As the reference with interrupts. The stack is in the first work RAM bank or the second
            if (was.pc >= 0x40 && was.pc <= 0x58 && !(was.pc & 7)) { uint8_t *r = (uint8_t *)mem.wram + (was.sp & 0x1FFF); debugf("I %02x from %02x%02x cycle %lu\n", was.pc, r[1], r[0], began); }
#endif
            sum = sum * 31 + was.pc; n++;
            uint32_t of[] = { was.pc, was.a << 8 | was.f, was.b << 8 | was.c, was.d << 8 | was.e, was.h << 8 | was.l, was.sp, began };
            for (int i = 0; i < 7; i++) all = all * 31 + of[i];
            if (n % EVERY == 0) { debugf("S %lu %08lx %08lx\n", n, sum, all); all = 0; }
#endif
        }
        if (cpu.unscaled >= end) { gb_pad(&cpu, &mem, pad(++f)); end += GB_FRAME; }
        cpu_wrap(&cpu);
    }
    debugf("TRACE end BENCH\n");
    while (1) {}
}
