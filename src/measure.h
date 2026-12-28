#pragma once
// Plays 2,400 frames with a fixed recording of buttons and measures the last 1,200, all in ticks.
#include "battery.h"
#include "run.h"
#include "speaker.h"
#ifndef SLOW
#define SLOW 0          // Extra ms of work in frames 1200 to 1499
#endif
#ifndef SCREEN
#define SCREEN SCREEN_FITTED
#endif

static uint8_t measure_pad(int f) {
    if (f < 900) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
enum { FRAMES = 2400, FROM = 1200 };
static inline void measure(cpu_t *cpu, mem_t *mem, uint32_t *r) {
    int lowest = 1 << 30; uint64_t shown = 0, rdp = 0, all = 0, mixed = 0, written = 0, drawn = 0, waited = 0; uint32_t heard = 0, dry = 0;
    run_start(SCREEN);
    for (int f = 0; f < FRAMES; f++) {
        uint32_t was = gSoundTicks, lists = gPictureTicks; const run_t *t = &gRun;
        run_frame(cpu, mem, measure_pad(f), f >= FROM && f < FROM + 300 ? SLOW : 0);
        for (int i = 0; i < t->samples; i += 16) heard = heard * 31 + *(uint32_t *)&t->sound[i * 2];
        if (f % 60 == 59) r[60 + f / 60] = heard;
        // Per 300 frames from the first one on: how often the sound ran dry, and the longest frame of the CPU alone
        r[44 + f / 300] = gSpeakerDry - dry; if (f % 300 == 299) dry = gSpeakerDry;
        if (t->game + t->saving > r[52 + f / 300]) r[52 + f / 300] = t->game + t->saving;
        if (t->saving > r[105]) r[105] = t->saving;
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
}
static inline void measure_print(const uint32_t *r) {
#if !LAB
    debugf("PLAY");
    for (int i = 0; i < 120; i++) debugf(" %lx", r[i]);
    debugf("\nBENCH play done\n");
#endif
}
