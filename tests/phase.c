// How long phase 3 of a line is: src/dots.h against SameBoy, with sprites, scrolling and windows by chance.
// phase FRAMES COLOR [SHOW]
// On the first Game Boy this read sees phase 3 for a dot longer than a program does (tests/line.py), so that is taken off.
#define GB_INTERNAL
#include <Core/gb.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "dots.h"

static uint32_t pixels[160 * 144], seed = 1;
static uint32_t any(uint32_t n) { seed = seed * 1664525 + 1013904223; return (seed >> 8) % n; }
static uint32_t encode(GB_gameboy_t *gb, uint8_t r, uint8_t g, uint8_t b) { return 0; }
int main(int argc, char **argv) {
    static GB_gameboy_t gb; static uint8_t rom[0x8000], boot[0x900]; int frames = atoi(argv[1]), color = atoi(argv[2]), show = argc > 3 ? atoi(argv[3]) : 0;
    GB_init(&gb, color ? GB_MODEL_CGB_E : GB_MODEL_DMG_B); GB_set_rgb_encode_callback(&gb, encode); GB_set_pixels_output(&gb, pixels);
    if (color) rom[0x143] = 0x80;
    GB_load_rom_from_buffer(&gb, rom, sizeof rom); GB_load_boot_rom_from_buffer(&gb, boot, color ? 0x900 : 0x100); gb.boot_rom_finished = true;
    GB_write_memory(&gb, 0xFF40, 0x91);
    static const char *kind[] = { "scrolling", "one sprite", "sprites", "window", "sprites and window" };
    long far[5][9] = { 0 };
    for (int n = 0; n < frames; n++) {
        while (gb.io_registers[GB_IO_LY] != 150) { gb.pc = 0x200; GB_run(&gb); }
        int k = n % 5, scx = any(256), lcdc = 0x93 | (any(2) ? 4 : 0) | (k >= 3 ? 0x20 : 0), wx = any(170), wy = k >= 3 ? any(100) : 200; uint8_t lines[144];
        memset(gb.oam, 0, sizeof gb.oam);
        if (k == 1) for (int i = 0; i < 9; i++) gb.oam[i * 4] = 16 + i * 16, gb.oam[i * 4 + 1] = any(170);
        if (k == 2 || k == 4) for (int i = 0; i < 40; i++) gb.oam[i * 4] = any(170), gb.oam[i * 4 + 1] = any(170);
        GB_write_memory(&gb, 0xFF40, lcdc); GB_write_memory(&gb, 0xFF43, scx); GB_write_memory(&gb, 0xFF4A, wy); GB_write_memory(&gb, 0xFF4B, wx);
        uint8_t regs[12] = { lcdc, 0, 0, scx, [10] = wy, wx }; sprite_dots(gb.oam, regs, lines);
        while (gb.io_registers[GB_IO_LY] != 0) { gb.pc = 0x200; GB_run(&gb); }
        for (int y = 0; y < 143; y++) {
            int length = 0; while (gb.io_registers[GB_IO_LY] == y) { gb.pc = 0x200; GB_run(&gb); length += (GB_read_memory(&gb, 0xFF41) & 3) == 3; }
            int ours = 43 + (((scx & 7) + lines[y] + (lcdc & 0x20 && y >= wy && wx < 167 ? 6 : 0) + !color) >> 2), d = ours - length;
            far[k][d < -4 ? 0 : d > 4 ? 8 : d + 4]++;
            if (d && show > 0 && y > 0) {
                printf("%s line %d ours %d SameBoy %d, scroll %d window %d:", kind[k], y, ours, length, scx & 7, wx); show--;
                int height = lcdc & 4 ? 16 : 8, c = 0; for (int i = 0; i < 40 && c < 10; i++) if (y + 16 >= gb.oam[i * 4] && y + 16 < gb.oam[i * 4] + height) printf(" %d", gb.oam[i * 4 + 1]), c++;
                putchar('\n');
            }
        }
    }
    for (int k = 0; k < 5; k++) { printf("PHASE %-18s", kind[k]); for (int d = 0; d < 9; d++) printf(" %+d:%ld", d - 4, far[k][d]); putchar('\n'); }
}
