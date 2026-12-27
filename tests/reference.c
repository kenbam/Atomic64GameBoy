// SameBoy as the reference: the same input and the same pictures as src/shots.c, or a list of instructions.
// reference GAME shots LAST EVERY | reference GAME trace FIRST COUNT | reference GAME sums COUNT EVERY
#ifndef GB_INTERNAL
#define GB_INTERNAL
#endif
#include <Core/gb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t pixels[160 * 144], last[160 * 144];
static unsigned long pictures, instructions, first, count, every, clock_now;
static unsigned long long now; static uint32_t sum; static int mode;
static uint32_t encode(GB_gameboy_t *gb, uint8_t r, uint8_t g, uint8_t b) { return r << 16 | g << 8 | b; }
static void vblank(GB_gameboy_t *gb, GB_vblank_type_t type) { memcpy(last, pixels, sizeof last); pictures++; }
static uint8_t pad(int f) {
    if (f < 0) return 0;
    if (f < 900) return f % 60 < 6 ? (f / 60 & 1 ? 0x01 : 0x08) : 0;
    return 0x10 | (f % 50 < 20 ? 0x01 : 0);
}
static void step(GB_gameboy_t *gb, uint16_t at, uint8_t opcode) {
    if (mode == 1 && instructions >= first && instructions < first + count)
        printf("T %lu %04x %04x %04x %04x %04x %04x ly %02x cycle %llu\n", instructions, at, gb->af, gb->bc, gb->de, gb->hl, gb->sp, gb->io_registers[GB_IO_LY], now / 8);
    sum = sum * 31 + at;
    instructions++;
    if (mode == 2 && instructions % every == 0) printf("S %lu %08x\n", instructions, sum);
}
int main(int argc, char **argv) {
    static GB_gameboy_t gb;
    FILE *f = fopen(argv[1], "rb"); static uint8_t rom[8 << 20]; size_t size = fread(rom, 1, sizeof rom, f);
    bool color = rom[0x143] & 0x80; if (argc > 5) color = atoi(argv[5]);
    mode = argv[2][0] == 't' ? 1 : argv[2][1] == 'u' ? 2 : 0;
    first = strtoul(argv[3], 0, 0); count = every = strtoul(argv[4], 0, 0);
    GB_init(&gb, color ? GB_MODEL_CGB_E : GB_MODEL_DMG_B);
    GB_set_rgb_encode_callback(&gb, encode); GB_set_vblank_callback(&gb, vblank);
    GB_set_color_correction_mode(&gb, GB_COLOR_CORRECTION_DISABLED); GB_set_pixels_output(&gb, pixels);
    static const GB_palette_t gray = {{{0x00,0x00,0x00},{0x55,0x55,0x55},{0xAA,0xAA,0xAA},{0xFF,0xFF,0xFF},{0xFF,0xFF,0xFF}}};
    GB_set_palette(&gb, &gray); GB_set_emulate_joypad_bouncing(&gb, false);
    GB_load_rom_from_buffer(&gb, rom, size);
    // A start-up program of our own: nothing but the way to 0100
    static uint8_t boot[0x900]; boot[0xFC] = 0x3E; boot[0xFD] = 0x01; boot[0xFE] = 0xE0; boot[0xFF] = 0x50;
    if (color) { memcpy(boot + 0xF8, (uint8_t[]){0x3E, 0x80, 0xE0, 0x4C, 0x3E, 0x11, 0xE0, 0x50}, 8); }
    GB_load_boot_rom_from_buffer(&gb, boot, color ? 0x900 : 0x100);
    while (gb.pc != 0x100) GB_run(&gb);
    memset(gb.ram, 0, gb.ram_size); memset(gb.vram, 0, gb.vram_size); memset(gb.oam, 0, sizeof gb.oam); memset(gb.hram, 0, sizeof gb.hram); memset(gb.mbc_ram, 0, gb.mbc_ram_size);
    static const uint8_t regs[][2] = { {0x26, 0xF1}, {0x24, 0x77}, {0x25, 0xF3}, {0x10, 0x80}, {0x11, 0xBF}, {0x12, 0xF3}, {0x47, 0xFC}, {0x48, 0xFF}, {0x49, 0xFF} };
    for (int i = 0; i < sizeof regs / 2; i++) GB_write_memory(&gb, 0xFF00 + regs[i][0], regs[i][1]);
    gb.af = color ? 0x1180 : 0x01B0; gb.bc = color ? 0 : 0x0013; gb.de = color ? 0xFF56 : 0x00D8; gb.hl = color ? 0x000D : 0x014D; gb.sp = 0xFFFE;
    GB_write_memory(&gb, 0xFF0F, 0xE1); GB_write_memory(&gb, 0xFF04, 0);
    if (gb.io_registers[GB_IO_LCDC] & 0x80) { GB_write_memory(&gb, 0xFF40, 0x11); }
    GB_write_memory(&gb, 0xFF40, 0x91);
    GB_set_execution_callback(&gb, step); pictures = 0;
    now = 0; unsigned long long target = 144 * 114 * 8ull;
    int frames = mode ? 1 << 30 : first;
    for (int n = 0; n < frames; n++, target += 17556 * 8) {
        uint8_t p = pad(n); GB_set_key_mask(&gb, p >> 4 | p << 4);
        while (now < target) { now += GB_run(&gb); if (mode == 1 && instructions >= first + count) return 0; if (mode == 2 && instructions >= first) return 0; }
        if (mode || n % every != every - 1) continue;
        printf("SHOT %d %lu %d\n", n, pictures, gb.io_registers[GB_IO_LCDC] >> 7);
        for (int y = 0; y < 144; y++) {
            printf("ROW ");
            for (int x = 0; x < 160; x += color ? 1 : 2) {
                if (color) printf("%06x", last[y * 160 + x]);
                else putchar("0123456789abcdef"[(3 - (last[y * 160 + x] & 255) / 85) << 2 | (3 - (last[y * 160 + x + 1] & 255) / 85)]);
            }
            putchar('\n');
        }
    }
}
