// Every game of a list runs twice: a whole frame in one go, as in the player, and one instruction at a time.
// Both have to give the same after every frame. One go can end behind an event that is due just then, and single steps
// before it, so only STREAK frames in a row that differ count. The frames end in the middle of a line for the same reason.
// The list is the one of many.c. Needs COUNT=3.
#include <libdragon.h>
#include <malloc.h>
#include <string.h>
#include "picture.h"
extern uint32_t gPhase3Extra, gHalfCycle; extern uint8_t gSpriteDots[]; extern int gPalleteDirty __attribute__((section(".data")));
#ifndef LAST
#define LAST 600
#endif
enum { STREAK = 5 };

static uint8_t pad(int f) {
    if (f < 400) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
static cpu_t cpu; static mem_t mem __attribute__((aligned(16)));
static uint32_t sum(const uint8_t *p, int size) { uint32_t s = 0; for (int i = 0; i < size; i += 4) s = s * 31 + *(const uint32_t *)(p + i); return s; }
typedef struct { uint32_t cycles, registers, ram, high, video; } state_t;
static state_t states[LAST];
static void show(const char *t, int f, const state_t *s) { debugf("%s frame %d cycles %lu registers %08lx ram %08lx high %08lx video %08lx\n", t, f, s->cycles, s->registers, s->ram, s->high, s->video); }
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); picture_init(); gPictureLate = gPictureSkip = true;
    static uint32_t list[512] __attribute__((aligned(16))); data_cache_hit_writeback_invalidate(list, sizeof list); dma_read(list, 0x10000000 + 0x1FE000, sizeof list);
    uint8_t *rom = memalign(16, 4 << 20); extern uint32_t gLinesState[5];      // In picture.c
    for (uint32_t g = 0; g < list[1]; g++) {
        uint32_t *e = list + 2 + g * 3; data_cache_hit_writeback_invalidate(rom, e[2]); dma_read(rom, 0x10000000 + e[1], e[2]); int differ = -1, few = 0;
        for (int steps = 0; steps < 2 && differ < 0; steps++) {
            memset(&mem, 0, sizeof mem); memset(gLinesState, 0, sizeof gLinesState); gLinesState[2] = 1; memset(gVramChanged, 1, sizeof gVramChanged);
            gStatReads = gPhase3Extra = gHalfCycle = 0; gPalleteDirty = 1; memset(gSpriteDots, 0, GB_HEIGHT);
            if (!gb_start(&cpu, &mem, rom, e[2])) { debugf("GAME %lu not supported\n", e[0]); differ = 0; free(mem.cart_ram); break; }
            uint32_t end = cpu.cycles + 140 * GB_LINE + 40; state_t first = {}; int streak = 0;
            for (int f = 0; f < LAST; f++) {
                gb_pad(&cpu, &mem, pad(f)); while ((int)(end - cpu.cycles) > 0) cpu_run(&cpu, &mem, steps ? 1 : end - cpu.cycles, 0);
                state_t s = { cpu.cycles, 0, sum((uint8_t *)mem.wram, mem.color_game ? 0x8000 : 0x2000), sum(&REG(&mem, 0xFF80), 124), sum((uint8_t *)mem.vram, mem.color_game ? 0x4000 : 0x2000) };
                uint32_t of[] = { cpu.pc, cpu.a << 8 | cpu.f, cpu.b << 8 | cpu.c, cpu.d << 8 | cpu.e, cpu.h << 8 | cpu.l, cpu.sp }; for (int i = 0; i < 6; i++) s.registers = s.registers * 31 + of[i];
                if (!steps) states[f] = s;
                else if (!memcmp(&s, &states[f], sizeof s)) streak = 0;
                else {
                    if (!streak++) first = s;
                    few++;
                    if (streak == STREAK) { differ = f - STREAK + 1; debugf("GAME %lu differs\n", e[0]); show("  in one go", differ, &states[differ]); show("  in steps ", differ, &first); break; }
                }
                uint32_t was = cpu.cycles; cpu_wrap(&cpu); end += (GB_FRAME << (REG(&mem, 0xFF4D) >> 7)) - (was - cpu.cycles);
            }
            free(mem.cart_ram);
        }
        if (differ < 0) debugf("GAME %lu same, %d of %d frames end elsewhere\n", e[0], few, LAST);
    }
    debugf("BENCH end\n");
    while (1) {}
}
