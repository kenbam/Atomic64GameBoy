// Many games one after another without a picture, for a comparison with SameBoy over a whole collection.
// Every 30 frames it prints a sum of the registers so far, one of the RAM and one of the video RAM.
// A list lies at 0x1FE000: "MANY", how many, then number, offset and size of each game.
#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include "picture.h"
extern uint32_t gPhase3Extra; extern uint8_t gSpriteDots[]; extern int gPalleteDirty __attribute__((section(".data")));
#ifdef OLD
#define gb_pad(cpu, m, p) gb_pad(m, p)
#endif
#ifndef LAST
#define LAST 2400
#endif

static uint8_t pad(int f) {
    if (f < 900) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
static cpu_t cpu; static mem_t mem __attribute__((aligned(16)));
static int left;
static void run(int cycles) { for (left += cycles; left > 0; cpu_wrap(&cpu)) left -= cpu_run(&cpu, &mem, left, 0); }
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); picture_init(); gPictureLate = gPictureSkip = true;
    static uint32_t list[512] __attribute__((aligned(16))); data_cache_hit_writeback_invalidate(list, sizeof list); dma_read(list, 0x10000000 + 0x1FE000, sizeof list);
    uint8_t *rom = memalign(16, 4 << 20); extern uint32_t gLinesState[5];      // In picture.c
    for (uint32_t g = 0; g < list[1]; g++) {
        uint32_t *e = list + 2 + g * 3; data_cache_hit_writeback_invalidate(rom, e[2]); dma_read(rom, 0x10000000 + e[1], e[2]);
        memset(&mem, 0, sizeof mem); memset(gLinesState, 0, sizeof gLinesState); gLinesState[2] = 1; memset(gVramChanged, 1, sizeof gVramChanged);
        gStatReads = gPhase3Extra = 0; gPalleteDirty = 1; memset(gSpriteDots, 0, GB_HEIGHT);
        debugf("GAME %lu\n", e[0]);
        if (!gb_start(&cpu, &mem, rom, e[2])) { debugf("NOT SUPPORTED\n"); free(mem.cart_ram); continue; }
        uint32_t path = 0; int size = mem.color_game ? 0x8000 : 0x2000; left = 0; run(144 * GB_LINE);
        for (int f = 0; f < LAST; f++) {
            gb_pad(&cpu, &mem, pad(f)); run(GB_FRAME - 9000);
            uint32_t of[] = { cpu.pc, cpu.a << 8 | cpu.f, cpu.b << 8 | cpu.c, cpu.d << 8 | cpu.e, cpu.h << 8 | cpu.l, cpu.sp }; for (int i = 0; i < 6; i++) path = path * 31 + of[i];
            if (f % 30 == 29) {
                uint32_t ram = 0, video = 0;
                for (int i = 0; i < size; i++) ram = ram * 31 + mem.wram[i];
                for (int i = 0; i < 127; i++) ram = ram * 31 + REG(&mem, 0xFF80 + i);
                for (int i = 0; i < (mem.color_game ? 0x4000 : 0x2000); i++) video = video * 31 + mem.vram[i];
                debugf("F %d %08lx %08lx %08lx\n", f, path, ram, video);
            }
            run(9000);
        }
        free(mem.cart_ram);
    }
    debugf("BENCH end\n");
    while (1) {}
}
