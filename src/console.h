#pragma once
// Hands results to `n64.py core` through cartridge memory: no card, no flash, no USB. LAB=0 prints them for the emulator.
#include <libdragon.h>

enum { BLOCK = 0x400 };
static uint32_t block[0x2000 / 4] __attribute__((aligned(16)));    // Only BLOCK is used. One turn of the data cache, so it moves nothing behind it in there
extern const uint32_t lab_mark[6];
__attribute__((used, aligned(16), section(".rodata.lab_mark"))) const uint32_t lab_mark[6] = { 0x4E363445, 0x4C414231, (uint32_t)block, BLOCK, (uint32_t)block, BLOCK };

static void store(uint32_t to, uint32_t value) { while (*(volatile uint32_t *)0xA4600010 & 3) {} *(volatile uint32_t *)to = value; while (*(volatile uint32_t *)0xA4600010 & 3) {} }
static uint32_t *console_begin(void) {
#if LAB
    // Writes to cartridge memory on, the only command that is sent
    store(0xBFFF0010, 0); store(0xBFFF0010, 0x5F554E4C); store(0xBFFF0010, 0x4F434B5F);
    store(0xBFFF0004, 1); store(0xBFFF0008, 1); store(0xBFFF0000, 0x43);
    while (*(volatile uint32_t *)0xBFFF0000 >> 31) {}
    store(0xB27FFFF0, 0);
    wait_ms(10000);     // n64.py looks 2 s after the upload. An end mark that is already there looks like old results.
#else
    debug_init_isviewer();
#endif
    block[0x80] = *(volatile const uint32_t *)lab_mark;
    return block + 0x84;
}
static void console_end(int frames) {
#if LAB
    block[0] = 0x454C4142; block[1] = 0x10000; block[2] = 0xFF010003; block[10] = BLOCK; block[11] = get_memory_size(); block[12] = frames;
    disable_interrupts();
    data_cache_hit_writeback(block, BLOCK);
    dma_write_raw_async(block, 0x12800000, BLOCK); dma_wait();
    store(0xB27FFFF4, BLOCK); store(0xB27FFFF0, 0x45454E44);
#else
    debugf("BENCH end\n");
#endif
    while (1) {}
}
