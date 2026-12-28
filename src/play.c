// A game with picture and sound in real time, for the console and the emulator. The sound sets the pace.
// The game lies at cartridge offset 0x200000.
#include "console.h"
#include "battery.h"
#include "flash.h"
#include "measure.h"
#include <malloc.h>
#include <string.h>

COLD static uint32_t flash_sum(const save_chip_t *chip) {
    static uint32_t b[SAVE_PAGE / 4] __attribute__((aligned(16))); uint32_t sum = 0; if (!chip) return 0;
    for (int at = 0; at < SAVE_SIZE; at += sizeof b) { chip->read(at, b, sizeof b); for (int i = 0; i < SAVE_PAGE / 4; i++) sum = sum * 31 + b[i]; }
    return sum;
}
COLD int main(void) {
    uint32_t *r = console_begin();
    int size = 0x8000 << (io_read(0x10200148) >> 24 & 15); uint8_t *rom = memalign(16, size);
    data_cache_hit_writeback_invalidate(rom, size); dma_read(rom, 0x10200000, size);
    static cpu_t cpu; static mem_t mem __attribute__((aligned(16)));
    if (!gb_start(&cpu, &mem, rom, size)) { debugf("PLAY not supported\n"); console_end(0); }
    const save_chip_t *chip = flash_chip(); r[100] = flash_sum(chip);
    uint32_t opening = TICKS_READ(); r[101] = battery_start(&mem, rom, chip, 0); r[102] = TICKS_READ() - opening; r[103] = gSave.kind; r[104] = gSave.sum;
    measure(&cpu, &mem, r);
    for (r[113] = 0; gSave.step; r[113]++) { battery_frame(&mem, cpu.unscaled); wait_ms(16); }
    r[106] = gSavesWritten; r[107] = gSave.sum; r[108] = gSave.failed; r[109] = gSave.number; r[110] = gSave.next_page; r[111] = gSave.size; r[112] = flash_sum(chip);
    gPictureLate = false; r[14] = picture_time(&mem); r[15] = REG(&mem, 0xFF4D) >> 7;
    debugf("PLAY");
    for (int i = 0; i < 120; i++) debugf(" %lx", r[i]);
    debugf("\nBENCH play done\n");
    console_end(FRAMES);
}
