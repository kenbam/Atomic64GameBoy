// For the console: our own program's time per frame, then the SM83 tests that lie at cartridge offset 0x200000.
#include "console.h"
#include "gb.h"
#include "tests.h"
#include "mix.h"

static uint32_t at = 0x10200000;
static bool tests_read(void *to, int size) {
    data_cache_hit_writeback_invalidate(to, (size + 15) & ~15);
    dma_read(to, at, size); at += size;
    return true;
}
int main(void) {
    uint32_t *r = console_begin();
    static cpu_t mix_cpu; static mem_t mix_mem;
    uint32_t worst = 0; uint64_t all = 0; int left = 0;
    mix_make(); gb_start(&mix_cpu, &mix_mem, mix_rom, sizeof mix_rom); mix_mem.rom_banks = 2;
    for (int f = 0; f < 600; f++) {
        disable_interrupts(); uint32_t t = TICKS_READ();
        left += GB_FRAME; left -= cpu_run(&mix_cpu, &mix_mem, left, 0);
        t = TICKS_READ() - t; enable_interrupts(); cpu_wrap(&mix_cpu);
        all += t; if (t > worst) worst = t;
    }
    uint32_t h = 0; for (int i = 0; i < 0x2000; i++) h = h * 31 + mix_mem.wram[i];
    r[0] = all / 600; r[1] = worst; r[2] = h; r[3] = REG(&mix_mem, 0xFF81); r[4] = gInstructions / 600;
    debugf("MIX ticks %lu worst %lu ram %08lx interrupts %lu instructions %lu\n", r[0], r[1], r[2], r[3], r[4]);
    // One set of tests may have run in this memory: the tables are made again there.
    tests_run(r + 8);
    console_end(600);
}
