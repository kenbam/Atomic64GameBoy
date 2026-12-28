#include "screen.h"
#include <libdragon.h>

static struct { int width, height, x, y; float scale; bool smooth; } place;
static uint32_t last; static bool opened; static struct { uint8_t *pixels; rspq_block_t *block; } made[3];

void screen_close(void) {
    if (!opened) return;
    rspq_wait(); for (int i = 0; i < 3; i++) if (made[i].pixels) { rspq_block_free(made[i].block); made[i].pixels = NULL; }
    display_close(); vi_close(); opened = false;     // display_init() counts vi_init() up, but display_close() doesn't count it down: full after 127
}
void screen_open(screen_t mode) {
    screen_close(); opened = true; bool large = mode == SCREEN_LARGE;
    display_init(large ? RESOLUTION_640x480 : RESOLUTION_320x240, DEPTH_16_BPP, 3, GAMMA_NONE, large ? FILTERS_RESAMPLE_ANTIALIAS_DEDITHER : FILTERS_RESAMPLE);
    rdpq_init();
    place.width = display_get_width(); place.height = display_get_height(); place.smooth = mode == SCREEN_FITTED;
    place.scale = large ? 3 : mode == SCREEN_FITTED ? 240.0f / GB_HEIGHT : 1;
    place.x = (place.width - GB_WIDTH * place.scale) / 2; place.y = (place.height - GB_HEIGHT * place.scale) / 2;
}

static void drawn(void *to) { display_show(to); picture_release(); }

// The border: one dark color, and a lighter line around the picture where there is room.
static void border(void) {
    int right = place.width - place.x, bottom = place.height - place.y, line = place.width / 320;
    color_t dark = RGBA32(16, 18, 24, 255), light = RGBA32(56, 60, 72, 255);
    rdpq_set_mode_fill(dark);
    if (place.y) { rdpq_fill_rectangle(0, 0, place.width, place.y); rdpq_fill_rectangle(0, bottom, place.width, place.height); }
    rdpq_fill_rectangle(0, place.y, place.x, bottom); rdpq_fill_rectangle(right, place.y, place.width, bottom);
    rdpq_set_fill_color(light);
    int top = place.y ? place.y - line * 2 : 0, end = place.y ? bottom + line * 2 : bottom;
    rdpq_fill_rectangle(place.x - line * 2, top, place.x - line, end); rdpq_fill_rectangle(right + line, top, right + line * 2, end);
    if (place.y) { rdpq_fill_rectangle(place.x - line * 2, top, right + line * 2, top + line); rdpq_fill_rectangle(place.x - line * 2, end - line, right + line * 2, end); }
}

// The lines from first to before end, which have the same colors
static void strip(const picture_t *p, int first, int end) {
    surface_t from = surface_make_linear(p->pixels, FMT_CI8, GB_WIDTH, GB_HEIGHT);
    rdpq_tex_upload_tlut(p->colors[p->lines[first].palette], 0, 65);
    rdpq_tex_blit(&from, place.x, place.y + first * place.scale, &(rdpq_blitparms_t){ .t0 = first, .height = end - first, .scale_x = place.scale, .scale_y = place.scale, .filtering = place.smooth });
}
static void mode(void) { rdpq_set_mode_standard(); rdpq_mode_tlut(TLUT_RGBA16); rdpq_mode_filter(place.smooth ? FILTER_BILINEAR : FILTER_POINT); }

// Most pictures have one set of colors. Their commands are the same each time, so they are recorded once per buffer.
static rspq_block_t *whole(const picture_t *p) {
    for (int i = 0; i < 3; i++) {
        if (made[i].pixels == p->pixels) return made[i].block;
        if (made[i].pixels) continue;
        rspq_block_begin(); border(); mode(); strip(p, 0, GB_HEIGHT);
        made[i].pixels = p->pixels; return made[i].block = rspq_block_end();
    }
    return NULL;
}

bool screen_show(void) {
    picture_t p = picture_last();
    if (!p.pixels || p.number == last) return false;
    surface_t *to = display_try_get(); if (!to) return false;
    last = p.number; picture_hold(p); rdpq_attach(to, NULL);
    int sets = p.lines[GB_HEIGHT - 1].palette + 1; rspq_block_t *b = !p.blank && sets == 1 ? whole(&p) : NULL;
    if (b) rspq_block_run(b);
    else {
        border();
        if (p.blank) { rdpq_set_mode_fill(color_from_packed16(p.colors[0][64])); rdpq_fill_rectangle(place.x, place.y, place.width - place.x, place.height - place.y); }
        else mode();
        for (int y = 0, end; !p.blank && y < GB_HEIGHT; y = end) {
            for (end = y + 1; end < GB_HEIGHT && p.lines[end].palette == p.lines[y].palette; end++) {}
            strip(&p, y, end);
        }
    }
    rdpq_detach_cb(drawn, to); rspq_flush();
    return true;
}

uint32_t screen_rdp_ticks(void) {
    static uint32_t was; uint32_t now = *(volatile uint32_t *)0xA4100018 & 0xFFFFFF, busy = (now - was) & 0xFFFFFF; was = now;
    return busy * 3 / 4;        // 62.5 million per second to 46.875
}
