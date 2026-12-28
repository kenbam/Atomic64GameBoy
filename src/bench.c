// The same input and the same 1200 frames as gb-bench of the first plan. No picture, no sound.
#include <libdragon.h>
#include <stdlib.h>
#include "gb.h"

static uint8_t pad(int f) {
    if (f < 900) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION);
    int size = 0; uint8_t *rom = asset_load("rom:/game.gb", &size);
    static cpu_t cpu; static mem_t mem;
    if (!gb_start(&cpu, &mem, rom, size)) { debugf("BENCH not supported\n"); while (1) {} }
    uint64_t all = 0, ran = 0; uint32_t worst = 0, last = 0; int left = 0;
    left = 144 * 114 - cpu_run(&cpu, &mem, 144 * 114, 0);  // Frames end at line 144, as in the other bench
    for (int f = 0; f < 2400; f++) {
        gb_pad(&cpu, &mem, pad(f)); gInstructions = 0;
        disable_interrupts(); uint32_t t = TICKS_READ();
        left += GB_FRAME; left -= cpu_run(&cpu, &mem, left, 0);
        last = TICKS_READ() - t; enable_interrupts();
        cpu_wrap(&cpu);
        if (f % 200 == 199) debugf("AT %d pc %04x lcdc %02x ly %d stop %d n %lu us %lu\n", f, cpu.pc, REG(&mem, 0xFF40), REG(&mem, 0xFF44), cpu.stop, gInstructions, (uint32_t)TICKS_TO_US(last));
        if (f < 1200) continue;
        all += last; ran += gInstructions; if (last > worst) worst = last;
    }
    uint32_t h = 0; for (int i = 0; i < 0x2000; i++) h = h * 31 + mem.wram[i];
    uint32_t v = 0; for (int i = 0; i < 0x2000; i++) v = v * 31 + mem.vram[i];
    debugf("BENCH us %lu worst %lu instructions %lu ram %08lx vram %08lx\n", (uint32_t)(TICKS_TO_US(all) / 1200), (uint32_t)TICKS_TO_US(worst), (uint32_t)(ran / 1200), h, v);
    if (gInstructions) for (int i = 0; i < 0x40A0; i += 32) {
        char line[65]; for (int j = 0; j < 32; j++) { int k = i + j; sprintf(line + j * 2, "%02x", k < 0x2000 ? mem.wram[k] : k < 0x4000 ? mem.vram[k - 0x2000] : mem.oam[k - 0x4000]); }
        debugf("MEM %s\n", line);
    }
    while (1) {}
}
