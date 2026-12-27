// Cost of the CPU in a Color game: every frame's time and speed, in classes. No picture, no sound.
#include <libdragon.h>
#include "gb.h"
#include <string.h>
#if COUNT > 1
extern uint32_t gProfile[0x10001];
#endif

static uint8_t pad(int f) {
    if (f < 1800) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION);
    int size = 0; uint8_t *rom = asset_load("rom:/game.gb", &size);
    static cpu_t cpu; static mem_t mem; static uint32_t classes[2][24];
    if (!gb_start(&cpu, &mem, rom, size)) { debugf("BENCH not supported\n"); while (1) {} }
    uint64_t all[2] = {}, ran[2] = {}; uint32_t worst[2] = {}, frames[2] = {}; int left = 0, worst_at = 0;
    for (int f = 0; f < 4800; f++) {
#if COUNT > 1
        if (f == 1800) memset(gProfile, 0, sizeof gProfile);
#endif
        gb_pad(&mem, pad(f)); gInstructions = 0;
        disable_interrupts(); uint32_t t = TICKS_READ();
        left += GB_FRAME; left -= cpu_run(&cpu, &mem, left, 0);
        t = TICKS_READ() - t; enable_interrupts();
        cpu_wrap(&cpu);
        int fast = REG(&mem, 0xFF4D) >> 7; uint32_t us = TICKS_TO_US(t);
        frames[fast]++; all[fast] += us; ran[fast] += gInstructions; if (us > worst[fast]) { worst[fast] = us; worst_at = f; }
        classes[fast][us / 1000 > 23 ? 23 : us / 1000]++;
        if (f % 600 == 599) debugf("AT %d pc %04x lcdc %02x stop %d us %lu fast %d\n", f, cpu.pc, REG(&mem, 0xFF40), cpu.stop, us, fast);
    }
#if COUNT > 1
    uint64_t sum = 0; for (int i = 0; i < 0x10000; i++) sum += gProfile[i];
    for (int n = 0; n < 60; n++) {
        int at = 1; for (int i = 1; i <= 0x10000; i++) if (gProfile[i] > gProfile[at]) at = i;
        uint8_t *p = at - 1 >= 0xFF80 ? &REG(&mem, at - 1) : mem.page[(at - 1) >> 12] + ((at - 1) & 0xFFF);
        debugf("HOT %04x %lu permille %02x %02x %02x\n", at - 1, (uint32_t)(gProfile[at] * 1000ull / sum), p[0], p[1], p[2]);
        gProfile[at] = 0;
    }
#endif
    for (int i = 0; i < 2; i++) if (frames[i]) {
        debugf("BENCH %s frames %lu us %lu worst %lu at %d instructions %lu ms:", i ? "double" : "single", frames[i], (uint32_t)(all[i] / frames[i]), worst[i], worst_at, (uint32_t)(ran[i] / frames[i]));
        for (int j = 0; j < 24; j++) debugf(" %lu", classes[i][j]);
        debugf("\n");
    }
    while (1) {}
}
