// For the console: our own program's time per frame, then the SM83 tests that lie at cartridge offset 0x200000.
// The results go to cartridge memory for `n64.py core`. No card, no flash, no USB. LAB=0 prints them for the emulator.
#include <libdragon.h>
#include "gb.h"
#include "tests.h"
#include "mix.h"

enum { BLOCK = 0x400 };
static uint32_t block[BLOCK / 4] __attribute__((aligned(16)));
extern const uint32_t lab_mark[6];
__attribute__((used, aligned(16), section(".rodata.lab_mark"))) const uint32_t lab_mark[6] = { 0x4E363445, 0x4C414231, (uint32_t)block, BLOCK, (uint32_t)block, BLOCK };

static uint32_t at = 0x10200000;
static bool tests_read(void *to, int size) {
    data_cache_hit_writeback_invalidate(to, (size + 15) & ~15);
    dma_read(to, at, size); at += size;
    return true;
}
static void store(uint32_t to, uint32_t value) { while (*(volatile uint32_t *)0xA4600010 & 3) {} *(volatile uint32_t *)to = value; while (*(volatile uint32_t *)0xA4600010 & 3) {} }

int main(void) {
#if LAB
    // Writes to cartridge memory on, the only command that is sent
    store(0xBFFF0010, 0); store(0xBFFF0010, 0x5F554E4C); store(0xBFFF0010, 0x4F434B5F);
    store(0xBFFF0004, 1); store(0xBFFF0008, 1); store(0xBFFF0000, 0x43);
    while (*(volatile uint32_t *)0xBFFF0000 >> 31) {}
    store(0xB27FFFF0, 0);
#else
    debug_init_isviewer();
#endif
    block[0x80] = *(volatile const uint32_t *)lab_mark;
    static cpu_t mix_cpu; static mem_t mix_mem;
    uint32_t *r = block + 0x84, worst = 0; uint64_t all = 0; int left = 0;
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
    debugf("BENCH end\n");
#if LAB
    block[0] = 0x454C4142; block[1] = 0x10000; block[2] = 0xFF010003; block[10] = BLOCK; block[11] = get_memory_size(); block[12] = 600;
    disable_interrupts();
    data_cache_hit_writeback(block, BLOCK);
    dma_write_raw_async(block, 0x12800000, BLOCK); dma_wait();
    store(0xB27FFFF4, BLOCK); store(0xB27FFFF0, 0x45454E44);
#endif
    while (1) {}
}
