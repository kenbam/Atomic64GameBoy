#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include "picture.h"
#include "dots.h"

void picture_send(mem_t *m);
DEFINE_RSP_UCODE(rsp_lines);
static uint32_t overlay;

line_t gLines[GB_HEIGHT] __attribute__((aligned(16)));
struct { uint32_t recorded, sent, sprites_changed, switched_on, sprites_copy; } gLinesState;
uint32_t gPhase3Extra; uint8_t gSpriteDots[GB_HEIGHT];
// The assembly takes these four as one block.
__asm__(".globl gLinesRecorded\n.set gLinesRecorded, gLinesState\n");

// What the RSP needs to bring its copy of video RAM up to date
typedef struct { uint32_t from; uint16_t to, bytes; } run_t;
// Lines that show the same video RAM and sprites. The RSP gets the jobs of a third of a picture at once.
typedef struct { uint32_t lines, run_count, runs, records, pixels, oam, pad[2]; } job_t;
enum { BLOCKS = 1024, PARTS = 4, PART = GB_HEIGHT / 3 };
typedef struct {
    line_t lines[GB_HEIGHT];
    uint8_t oam[GB_HEIGHT][0xA0];
    job_t jobs[GB_HEIGHT];
    uint8_t blocks[BLOCKS][16];
    run_t runs[BLOCKS];
    uint16_t colors[GB_HEIGHT][68] __attribute__((aligned(8)));
    volatile uint32_t (*done)[4]; uint8_t *pixels;      // Uncached
    uint32_t blank, number, jobs_used, jobs_sent, parts, oams, palettes, used, used_runs;
} frame_t;
enum { FRAMES = 3 };
static frame_t frames[FRAMES] __attribute__((aligned(16))), *frame = frames;    // The second is the one in work
static uint8_t *copy;                   // Video RAM as the RSP sees it, uncached
static uint32_t number;
static bool hidden;                     // This picture is not drawn
static bool touched = true;             // Video RAM may have changed
static bool window_reached; static uint8_t window_line;
static volatile uint32_t held;          // Number of the picture that the RDP reads
bool gPictureLate, gPictureSkip; uint32_t gPictureSkipped;
uint32_t gPictureWait, gPictureBatches, gPictureTicks, gPictureBlocks, gPictureFull;
extern char WRITE_VRAM_MARKED[];

void picture_init(void) {
    for (int i = 0; i < FRAMES; i++) {
        frames[i].pixels = malloc_uncached_aligned(16, GB_HEIGHT * GB_WIDTH); memset(frames[i].pixels, 0, GB_HEIGHT * GB_WIDTH);
        frames[i].done = malloc_uncached_aligned(16, PARTS * sizeof frames[i].done[0]);
    }
    gLinesState.sprites_changed = 1; copy = malloc_uncached_aligned(16, 0x4000); memset(copy, 0, 0x4000);
    memset(gVramChanged, 1, sizeof gVramChanged);
    rspq_init(); overlay = rspq_overlay_register(&rsp_lines);
}

void picture_hold(picture_t p) { held = p.number; }
void picture_release(void) { held = 0; }
static bool finished(frame_t *f) { return !f->parts || f->done[f->parts - 1][0]; }
static void wait_for(frame_t *f) {
    if (finished(f)) return;
    uint32_t start = TICKS_READ();
    RSP_WAIT_LOOP(500) if (f->done[f->parts - 1][0]) break;
    gPictureWait += TICKS_READ() - start;
}

static void send_jobs(void) {
    int first = frame->jobs_sent, n = frame->jobs_used - first; if (!n) return;
    data_cache_hit_writeback(&frame->jobs[first], n * sizeof(job_t));
    volatile uint32_t *done = frame->done[frame->parts++]; done[0] = 0; MEMORY_BARRIER();
    rspq_write(overlay, 0, n, PhysicalAddr(&frame->jobs[first]), PhysicalAddr(copy), PhysicalAddr(done)); rspq_flush();
    frame->jobs_sent = frame->jobs_used;
}

// Lists the 16-byte blocks that changed. There is room for a whole Color video RAM in each frame.
// A game that changes more, spread over many lines, loses this picture, or waits for the RSP if it must not be late.
static bool list_blocks(mem_t *m, job_t *job) {
    job->run_count = 0; if (!touched) return true;
    touched = m->write[8] == WRITE_VRAM_MARKED;     // Writes can go on without a call to picture_finish
    int count = 0;
    for (int b = 0; b <= m->color_game; b++) for (int g = 0; g < 16; g++) if (gVramChanged[b].group[g])
        for (int i = g * 32; i < g * 32 + 32; i++) count += gVramChanged[b].block[i];
    if (!count) return true;
    if (frame->used + count > BLOCKS) {
        gPictureFull++; touched = true;
        frame->jobs_used--; send_jobs();
        if (gPictureLate) { hidden = true; gPictureSkipped++; return false; }
        frame->jobs_used++; wait_for(frame); frame->used = frame->used_runs = 0;
        frame->jobs_sent = frame->jobs_used - 1; frame->parts = 0; touched = m->write[8] == WRITE_VRAM_MARKED;
    }
    int first = frame->used, first_run = frame->used_runs; run_t *run = NULL; int last = -2;
    for (int b = 0; b <= m->color_game; b++) for (int g = 0; g < 16; g++) if (gVramChanged[b].group[g]) {
        uint8_t *marks = gVramChanged[b].block + g * 32; gVramChanged[b].group[g] = 0;
        for (int k = 0; k < 32; k++) if (marks[k]) {
            int i = b * 0x200 + g * 32 + k; marks[k] = 0;
            uint64_t *to = (uint64_t *)frame->blocks[frame->used], *from = (uint64_t *)(m->vram + i * 16);
            to[0] = from[0]; to[1] = from[1];
            if (i == last + 1 && run->bytes < 432) run->bytes += 16;
            else { run = &frame->runs[frame->used_runs++]; *run = (run_t){ PhysicalAddr(to), i * 16, 16 }; }
            last = i; frame->used++;
        }
    }
    data_cache_hit_writeback(frame->blocks[first], count * 16);
    data_cache_hit_writeback(&frame->runs[first_run], (frame->used_runs - first_run) * sizeof(run_t));
    gPictureBlocks += count; job->run_count = frame->used_runs - first_run; job->runs = PhysicalAddr(&frame->runs[first_run]);
    return true;
}
static uint8_t *copy_sprites(mem_t *m) {
    uint64_t *now = (uint64_t *)m->oam, *last = (uint64_t *)frame->oam[frame->oams - 1];
    if (frame->oams && !gLinesState.sprites_copy) return (uint8_t *)last;
    gLinesState.sprites_copy = 0;
    if (frame->oams) { int i = 0; while (i < 20 && now[i] == last[i]) i++; if (i == 20) return (uint8_t *)last; }
    uint8_t *to = frame->oam[frame->oams++]; memcpy(to, now, 0xA0); data_cache_hit_writeback(to, 0xA0);
    return to;
}

// Before the first change of a color after some lines
extern int gPalleteDirty __attribute__((section(".data")));     // In asm
uint16_t gShades[4] = { 0xFFFF, 0xAD6B, 0x5295, 0x0001 };
void picture_colors(mem_t *m) { if (gLinesState.recorded != gLinesState.sent) picture_send(m); }

static uint32_t shades_now;
static void list_colors(mem_t *m, line_t *l) {
    uint32_t shades = l->bgp << 16 | l->obp0 << 8 | l->obp1;
    if (!frame->palettes || (m->color_game ? gPalleteDirty : shades != shades_now)) {
        uint16_t *to = frame->colors[frame->palettes++]; shades_now = shades; gPalleteDirty = 0;
        if (m->color_game) for (int i = 0; i < 64; i++) { int c = __builtin_bswap16(m->colors[i]); to[i] = (c & 31) << 11 | (c & 0x3E0) << 1 | (c >> 9 & 0x3E) | 1; }
        else for (int i = 0; i < 40; i++) to[i] = gShades[(i < 32 ? l->bgp : i < 36 ? l->obp0 : l->obp1) >> (i & 3) * 2 & 3];
        to[64] = m->color_game ? 0xFFFF : gShades[0]; data_cache_hit_writeback(to, sizeof frame->colors[0]);
    }
    l->palette = frame->palettes - 1;
}

static void draw(mem_t *m, int first, int end) {
    for (int i = first; i < end; i++) {
        line_t *l = &gLines[i];
        if (i == l->wy) window_reached = true;
        bool shown = window_reached && (l->lcdc & 0x20) && l->wx <= 166 && ((l->lcdc & 1) || m->color_game);
        l->window = shown ? window_line++ : 0xFF;
        list_colors(m, l); frame->lines[i] = *l;
    }
    job_t *job = &frame->jobs[frame->jobs_used++];
    if (!list_blocks(m, job)) return;
    data_cache_hit_writeback(&frame->lines[first], (end - first) * sizeof(line_t));
    job->lines = first << 16 | (end - first) << 8 | m->color_game; job->records = PhysicalAddr(&frame->lines[first]);
    job->pixels = PhysicalAddr(frame->pixels + first * GB_WIDTH); job->oam = PhysicalAddr(copy_sprites(m));
    gPictureBatches++;
    if (end >= (int)(frame->parts + 1) * PART || end == GB_HEIGHT) send_jobs();
}

static void send(mem_t *m) {
    int first = gLinesState.sent, end = gLinesState.recorded;
    if (first == 0) {
        frame = frames + number % FRAMES; send_jobs();      // Of a picture that the LCD going off cut short
        hidden = gPictureLate && (gPictureSkip || !finished(frame) || (held && frame->number == held)); gPictureSkipped += hidden;
        if (!hidden) { wait_for(frame); frame->parts = frame->jobs_used = frame->jobs_sent = frame->oams = frame->palettes = frame->used = frame->used_runs = 0; window_reached = false; window_line = 0; }
    }
    if (first == end) return;
    if (!hidden) draw(m, first, end);
    gLinesState.sent = end;
    if (end == GB_HEIGHT) {
        gLinesState.sent = gLinesState.recorded = 0; if (hidden) return;
        frame->blank = gLinesState.switched_on; gLinesState.switched_on = 0; frame->number = ++number;
    }
}

// Hands the recorded lines to the RSP.
void picture_send(mem_t *m) { uint32_t start = TICKS_READ(); send(m); gPictureTicks += TICKS_READ() - start; }

void picture_sprites(mem_t *m) {
    gLinesState.sprites_changed = 0;
    if (!gStatReads && !(REG(m, 0xFF41) & 0x08)) { memset(gSpriteDots, 0, GB_HEIGHT); return; }       // Nobody would notice
    sprite_dots(m->oam, &REG(m, 0xFF40), gSpriteDots);
}

// Video RAM is about to change: the recorded lines go to the RSP with the old one.
void picture_finish(mem_t *m) {
    if (gLinesState.recorded != gLinesState.sent) picture_send(m);
    m->write[8] = m->write[9] = WRITE_VRAM_MARKED; touched = true;
}

picture_t picture_last(void) {
    if (!number) return (picture_t){0};
    frame_t *f = frames + (number - 1) % FRAMES;
    if (!gPictureLate) wait_for(f);
    else if (!finished(f)) { if (number < 2) return (picture_t){0}; f = frames + (number - 2) % FRAMES; if (!finished(f)) return (picture_t){0}; }
    return (picture_t){ f->pixels, f->lines, f->colors, f->number, f->blank };
}

uint32_t picture_time(mem_t *m) {
    wait_for(frame);
    gLinesState.sent = 0; uint32_t start = TICKS_READ();
    for (int y = 8; y <= GB_HEIGHT; y += 8) { gLinesState.recorded = y; picture_send(m); }
    wait_for(frame);
    return TICKS_READ() - start;
}
