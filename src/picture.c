#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include "picture.h"

DEFINE_RSP_UCODE(rsp_lines);
static uint32_t overlay;

line_t gLines[GB_HEIGHT] __attribute__((aligned(16)));
struct { uint32_t recorded, sent, sprites_changed, switched_on; } gLinesState;
uint32_t gPhase3Extra; uint8_t gSpriteDots[GB_HEIGHT];
// The assembly takes these four as one block.
__asm__(".globl gLinesRecorded\n.set gLinesRecorded, gLinesState\n");

typedef struct {
    uint8_t pixels[GB_HEIGHT][GB_WIDTH];
    line_t lines[GB_HEIGHT];
    uint8_t oam[BATCHES][0xA0];
    volatile uint32_t done[BATCHES][4];
    uint32_t blank, pad[3];
} frame_t;
static frame_t *frames, *frame;         // The second is the one in work, uncached
static uint32_t number, batches, waited;
static bool window_reached, vram_clean; static uint8_t window_line;
uint32_t gPictureWait, gPictureBatches;

void picture_init(void) {
    frames = malloc_uncached_aligned(16, 2 * sizeof(frame_t)); frame = frames;
    memset(frames, 0, 2 * sizeof(frame_t));
    rspq_init(); overlay = rspq_overlay_register(&rsp_lines);
}

static void wait_for_all(void) {
    if (waited == batches) return;
    uint32_t start = TICKS_READ();
    RSP_WAIT_LOOP(500) if (frame->done[batches - 1][0]) break;
    waited = batches; gPictureWait += TICKS_READ() - start;
}

// Hands the recorded lines to the RSP.
void picture_send(mem_t *m) {
    int first = gLinesState.sent, end = gLinesState.recorded;
    if (first == 0) {
        if (batches) { wait_for_all(); if (number) frame = frames + (number & 1); }
        batches = waited = 0; window_reached = false; window_line = 0;
    }
    if (first == end) return;
    for (int i = first; i < end; i++) {
        line_t *l = &gLines[i];
        if (i == l->wy) window_reached = true;
        bool shown = window_reached && (l->lcdc & 0x20) && l->wx <= 166 && ((l->lcdc & 1) || m->color_game);
        l->window = shown ? window_line++ : 0xFF;
        frame->lines[i] = *l;
    }
    if (!vram_clean) { data_cache_hit_writeback(m->vram, m->color_game ? 0x4000 : 0x2000); vram_clean = true; }
    memcpy(frame->oam[batches], m->oam, 0xA0);
    frame->done[batches][0] = 0;
    MEMORY_BARRIER();
    rspq_write(overlay, 0, first << 16 | (end - first) << 8 | m->color_game, PhysicalAddr(m->vram), PhysicalAddr(&frame->lines[first]), PhysicalAddr(frame->pixels[first]), PhysicalAddr(frame->oam[batches]), PhysicalAddr(&frame->done[batches][0]));
    rspq_flush();
    batches++; gPictureBatches++;
    gLinesState.sent = end;
    if (end == GB_HEIGHT) { frame->blank = gLinesState.switched_on; gLinesState.switched_on = 0; number++; gLinesState.sent = gLinesState.recorded = 0; }
}

// Dots that the sprites add to each line, for games that look at STAT: 6 each, and up to 5 more for the first one over a background tile.
void picture_sprites(mem_t *m) {
    gLinesState.sprites_changed = 0;
    if (!gStatReads && !(REG(m, 0xFF41) & 0x08)) return;       // Nobody would notice
    static uint32_t tiles[GB_HEIGHT + 16]; static uint8_t dots[GB_HEIGHT + 16], count[GB_HEIGHT + 16];
    memset(tiles, 0, sizeof tiles); memset(dots, 0, sizeof dots); memset(count, 0, sizeof count);
    int height = REG(m, 0xFF40) & 4 ? 16 : 8, scroll = REG(m, 0xFF43);
    for (int i = 0; i < 160; i += 4) {
        int y = m->oam[i], x = m->oam[i + 1];
        if (y <= 16 - height || y >= GB_HEIGHT + 16) continue;
        int place = x + scroll, right = 7 - (place & 7) - 2; if (right < 0) right = 0;
        uint32_t bit = 1u << (place >> 3 & 31);
        for (int l = y; l < y + height; l++) if (l < GB_HEIGHT + 16 && count[l] < 10) {
            count[l]++;
            if (x >= 168) continue;
            dots[l] += x == 0 ? 11 : tiles[l] & bit ? 6 : 6 + right;
            tiles[l] |= bit;
        }
    }
    memcpy(gSpriteDots, dots + 16, GB_HEIGHT);
}

// Video RAM is about to change: everything recorded is drawn first, then writes go straight to memory.
void picture_finish(mem_t *m) {
    if (gLinesState.recorded != gLinesState.sent) picture_send(m);
    wait_for_all();
    vram_clean = false;
    map_vram(m);
}

picture_t picture_last(void) {
    if (!number) return (picture_t){0};
    wait_for_all();
    frame_t *f = frames + ((number - 1) & 1);
    return (picture_t){ f->pixels[0], f->lines, number, f->blank };
}

uint32_t picture_time(mem_t *m) {
    if (batches) wait_for_all();
    gLinesState.sent = 0; uint32_t start = TICKS_READ();
    for (int y = 8; y <= GB_HEIGHT; y += 8) { gLinesState.recorded = y; picture_send(m); }
    wait_for_all();
    return TICKS_READ() - start;
}
