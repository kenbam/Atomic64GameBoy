// A game with picture and sound in real time, for the console and the emulator. The sound sets the pace.
// The game lies at cartridge offset 0x200000. SLOW: extra ms of work in frames 1200 to 1499.
#include "console.h"
#include "battery.h"
#include "flash.h"
#include "run.h"
#include "speaker.h"
#include <malloc.h>
#include <string.h>
#ifndef SLOW
#define SLOW 0
#endif
#ifndef SCREEN
#define SCREEN SCREEN_FITTED
#endif

static uint32_t flash_sum(const save_chip_t *chip) {
    static uint32_t b[SAVE_PAGE / 4] __attribute__((aligned(16))); uint32_t sum = 0; if (!chip) return 0;
    for (int at = 0; at < SAVE_SIZE; at += sizeof b) { chip->read(at, b, sizeof b); for (int i = 0; i < SAVE_PAGE / 4; i++) sum = sum * 31 + b[i]; }
    return sum;
}
static uint8_t pad(int f) {
    if (f < 900) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
enum { FRAMES = 2400, FROM = 1200 };
int main(void) {
    uint32_t *r = console_begin();
    int size = 0x8000 << (io_read(0x10200148) >> 24 & 15); uint8_t *rom = memalign(16, size);
    data_cache_hit_writeback_invalidate(rom, size); dma_read(rom, 0x10200000, size);
    static cpu_t cpu; static mem_t mem __attribute__((aligned(16)));
    if (!gb_start(&cpu, &mem, rom, size)) { debugf("PLAY not supported\n"); console_end(0); }
    const save_chip_t *chip = flash_chip(); r[100] = flash_sum(chip);
    uint32_t opening = TICKS_READ(), longest_step = 0; r[101] = battery_start(&mem, rom, chip, 0); r[102] = TICKS_READ() - opening; r[103] = gSave.kind; r[104] = gSave.sum;
    int lowest = 1 << 30; uint64_t shown = 0, rdp = 0, all = 0, mixed = 0, written = 0, drawn = 0, waited = 0; uint32_t heard = 0, dry = 0;
    run_start(SCREEN);
    for (int f = 0; f < FRAMES; f++) {
        uint32_t was = gSoundTicks, lists = gPictureTicks; const run_t *t = &gRun;
        run_frame(&cpu, &mem, pad(f), f >= FROM && f < FROM + 300 ? SLOW : 0);
        for (int i = 0; i < t->samples; i += 16) heard = heard * 31 + *(uint32_t *)&t->sound[i * 2];
        if (f % 60 == 59) r[60 + f / 60] = heard;
        // Per 300 frames from the first one on: how often the sound ran dry, and the longest frame of the CPU alone
        r[44 + f / 300] = gSpeakerDry - dry; if (f % 300 == 299) dry = gSpeakerDry;
        if (t->game + t->saving > r[52 + f / 300]) r[52 + f / 300] = t->game + t->saving;
        if (t->saving > longest_step) longest_step = t->saving;
        r[114] += gSave.step != 0;
        if (f < FROM) continue;
        if (t->left < lowest) lowest = t->left;
        shown += t->showing; rdp += t->rdp; all += t->all; mixed += t->mixing; written += gSoundTicks - was; drawn += gPictureTicks - lists; waited += t->waited;
        if (t->all > r[1]) { r[1] = t->all; r[7] = f; }
        int ms = t->all / 46875; r[20 + (ms > 23 ? 23 : ms)]++;
    }
    int n = FRAMES - FROM; r[16] = shown / n; r[17] = rdp / n;
    r[0] = all / n; r[2] = mixed / n; r[3] = written / n; r[4] = drawn / n; r[5] = gPictureBatches / FRAMES; r[6] = waited / n;
    r[8] = lowest; r[9] = gSpeakerDry; r[10] = gPictureSkipped; r[11] = gPictureFull; r[12] = gPictureBlocks / FRAMES; r[13] = picture_last().number;
    for (r[113] = 0; gSave.step; r[113]++) { battery_frame(&mem, cpu.unscaled); wait_ms(16); }
    r[105] = longest_step; r[106] = gSavesWritten; r[107] = gSave.sum; r[108] = gSave.failed; r[109] = gSave.number; r[110] = gSave.next_page; r[111] = gSave.size; r[112] = flash_sum(chip);
    gPictureLate = false; r[14] = picture_time(&mem); r[15] = REG(&mem, 0xFF4D) >> 7;
    debugf("PLAY");
    for (int i = 0; i < 120; i++) debugf(" %lx", r[i]);
    debugf("\nBENCH play done\n");
    console_end(FRAMES);
}
