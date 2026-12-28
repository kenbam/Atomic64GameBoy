// SameBoy as the reference: the same input and the same pictures as src/shots.c, or a list of instructions.
// reference GAME frames LAST EVERY | shots LAST EVERY | trace FIRST COUNT | sums COUNT EVERY | sound FRAMES SHOW
// interrupts COUNT 0 prints the first instruction of each interrupt in COUNT instructions.
// sound gives src/sound.c the same register writes and compares each channel, sample by sample.
#ifndef GB_INTERNAL
#define GB_INTERNAL
#endif
#include <Core/gb.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sound.h"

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
static bool steady;      // Not for pictures
static unsigned long long clock8;       // Cycles of the CPU, in eighths
static int over;
static int run(GB_gameboy_t *gb) { int part = gb->cgb_double_speed ? 2 : 1, n = GB_run(gb); clock8 += n * part - over; over = 0; return n; }
static void step(GB_gameboy_t *gb, uint16_t at, uint8_t opcode) {
    if (steady && gb->joyp_switching_delay) gb->joyp_switching_delay = 1;     // Else each first read after a select differs, 12 cycles on a Game Boy
    static unsigned long long stopped;       // A change of speed isn't a whole number of cycles. Count it as our core does
    if (stopped && clock8 - stopped > 8 * 32000) clock8 = stopped + 8 * 32771, over = 8;
    stopped = opcode == 0x10 && gb->cgb_mode && gb->io_registers[GB_IO_KEY1] & 1 ? clock8 : 0;
    if (getenv("LINES")) {
        static uint32_t key; uint32_t k = gb->io_registers[GB_IO_LY] << 8 | (gb->io_registers[GB_IO_LCDC] & 0x80) | gb->cgb_double_speed;
        if (k != key && instructions >= first && instructions < first + count) printf("L %lu %04x ly %02x lcd %d fast %d cycle %llu\n", instructions, at, k >> 8, k >> 7 & 1, k & 1, now / 4);
        key = k;
    } else if (mode == 1 && instructions >= first && instructions < first + count)
        printf("T %lu %04x %04x %04x %04x %04x %04x ly %02x cycle %llu\n", instructions, at, gb->af, gb->bc, gb->de, gb->hl, gb->sp, gb->io_registers[GB_IO_LY], clock8 / 8);
    if (mode == 1 && instructions == first) {       // What the length of phase 3 depends on
        printf("STATE"); for (int i = 0x40; i < 0x4C; i++) printf(" %02x", gb->io_registers[i]);
        printf(" sprites"); for (int i = 0; i < 160; i += 4) if (gb->oam[i]) printf(" %d,%d", gb->oam[i], gb->oam[i + 1]);
        putchar('\n');
    }
    if (mode == 3 && at >= 0x40 && at <= 0x58 && !(at & 7)) printf("I %02x from %02x%02x cycle %llu\n", at, gb->ram[(gb->sp & 0x1FFF) + 1], gb->ram[gb->sp & 0x1FFF], clock8 / 8);
    sum = sum * 31 + at;
    static uint32_t all; uint32_t of[] = { at, gb->af, gb->bc, gb->de, gb->hl, gb->sp, clock8 / 8 };
    for (int i = 0; i < 7; i++) all = all * 31 + of[i];
    instructions++;
    if (mode == 2 && instructions % every == 0) { printf("S %lu %08x %08x\n", instructions, sum, all); all = 0; }
}
// Sound: one copy of ours for each channel
static sound_t ours[4]; static uint32_t units; static int level[4][2]; static bool sound;
enum { KEEP = 4096 };
static int64_t theirs[4][KEEP][2]; static uint32_t base; static unsigned long same[4], total, heard[4], events, late_events; static double error[4], power_of[4]; static int worst[4];
static void look(GB_gameboy_t *gb) {
    int volumes = gb->io_registers[GB_IO_NR50], sides = gb->io_registers[GB_IO_NR51];
    for (int i = 0; i < 4; i++) {
        int v = GB_apu_is_DAC_enabled(gb, i) ? 15 - 2 * gb->apu.samples[i] : 0;
        level[i][0] = sides >> (4 + i) & 1 ? v * ((volumes >> 4 & 7) + 1) : 0; level[i][1] = sides >> i & 1 ? v * ((volumes & 7) + 1) : 0;
    }
}
static void unit(GB_gameboy_t *gb, GB_sample_t *sample) {
    for (int i = 0; i < 4; i++) for (int k = 0; k < 2; k++) theirs[i][(units - base) / 64][k] += level[i][k];
    units++; look(gb);
    // The late start of the noise comes after this and before the next one
    static int late; if (late == 1 && !gb->apu.noise_channel.dmg_delayed_start && gb->io_registers[GB_IO_NR42] & 0xF8) {
        int volumes = gb->io_registers[GB_IO_NR50], sides = gb->io_registers[GB_IO_NR51];
        level[3][0] = sides >> 7 ? 15 * ((volumes >> 4 & 7) + 1) : 0; level[3][1] = sides >> 3 & 1 ? 15 * ((volumes & 7) + 1) : 0;
    }
    late = gb->apu.noise_channel.dmg_delayed_start;
}
void __real_GB_apu_write(GB_gameboy_t *gb, uint8_t reg, uint8_t value);
void __wrap_GB_apu_write(GB_gameboy_t *gb, uint8_t reg, uint8_t value) {
    if (!sound) { __real_GB_apu_write(gb, reg, value); return; }
    GB_apu_run(gb, true);
    for (int i = 0; i < 4; i++) sound_write(&ours[i], units, 0xFF00 + reg, reg == GB_IO_NR51 ? value & 0x11 << i : value);
    if (getenv("LOG") && getenv("SQUARE") && units / 35112 - strtoul(getenv("LOG"), 0, 0) < 20 && reg >= 0x10 && reg < 0x15) { channel_t *c = &ours[0].channel[0]; printf("write %02x = %02x at %u: index %d next %d running %d, theirs %d %d delay %d active %d just %d length %d\n", reg, value, units, c->index, c->next - units, c->running, gb->apu.square_channels[0].current_sample_index, gb->apu.square_channels[0].sample_countdown, gb->apu.square_channels[0].delay, gb->apu.is_active[0], gb->apu.square_channels[0].just_reloaded, gb->apu.square_channels[0].sample_length); }
    __real_GB_apu_write(gb, reg, value); look(gb);
    if (getenv("LOG") && units / 35112 - strtoul(getenv("LOG"), 0, 0) < 20) printf("write %02x = %02x at %u, noise %04x %d run %d, theirs %04x %d run %d %d, %04x %d %d %d, %04x %d\n", reg, value, units, ours[3].channel[3].count, ours[3].channel[3].next - units, ours[3].channel[3].running, gb->apu.noise_channel.counter, gb->apu.noise_channel.counter_countdown, gb->apu.noise_counter_active, gb->apu.noise_background_counter_active, ours[3].channel[3].state, ours[3].channel[3].latch, ours[3].channel[3].stale, ours[3].channel[3].period, gb->apu.noise_channel.lfsr, gb->apu.noise_feedback_latch);
}
void __real_GB_apu_div_event(GB_gameboy_t *gb);
void __wrap_GB_apu_div_event(GB_gameboy_t *gb) {
    if (!sound) { __real_GB_apu_div_event(gb); return; }
    GB_apu_run(gb, true); events++;
    for (int i = 0; i < 4; i++) {
        if (!ours[i].high && ours[i].event - units >= 2040 && ours[i].event - units <= 2050) continue;     // Done a moment before
        if (!ours[i].high) sound_run(&ours[i], ours[i].event);
        if (ours[i].event != units) { if (!i && late_events++ < 5) printf("event at %u, ours %u\n", units, ours[i].event); ours[i].event = units; }
        sound_run(&ours[i], units);
    }
    __real_GB_apu_div_event(gb); look(gb);
}
void __real_GB_apu_div_secondary_event(GB_gameboy_t *gb);
void __wrap_GB_apu_div_secondary_event(GB_gameboy_t *gb) { if (sound) GB_apu_run(gb, true); __real_GB_apu_div_secondary_event(gb); if (sound) look(gb); }
static bool written(GB_gameboy_t *gb, uint16_t addr, uint8_t value) {
    if (sound && addr == 0xFF04) { GB_apu_run(gb, true); for (int i = 0; i < 4; i++) { sound_div(&ours[i], units); ours[i].event += base ? 1 : -2; } }
    return true;
}
static void compare(GB_gameboy_t *gb, int frame) {
    static int16_t out[KEEP * 2]; int n = (units - base) / 64 & ~1;
    for (int i = 0; i < 4; i++) {
        sound_t *s = &ours[i]; sound_finish(s, units); int sum[2] = { s->sum[0], s->sum[1] };
        for (int k = 0; k < n; k++) {
            int d = 0;
            for (int j = 0; j < 2; j++) { sum[j] += s->steps[k][j]; int e = sum[j] - theirs[i][k][j]; if (abs(e) > abs(d)) d = e; error[i] += (double)e * e; power_of[i] += (double)theirs[i][k][j] * theirs[i][k][j]; }
            if (!d) same[i]++; else {
                static unsigned long shown; static int last[4] = { -1, -1, -1, -1 }; if (abs(d) > worst[i]) worst[i] = abs(d);
                if (last[i] != frame && shown < every && abs(d) > (getenv("MIN") ? atoi(getenv("MIN")) : 0) && (!getenv("ONLY") || atoi(getenv("ONLY")) == i + 1)) { shown++; printf("frame %d channel %d sample %d time %u by %d, ours level %d index %d next %d state %04x count %04x, theirs %d index %d countdown %d state %04x count %04x, length %d %d shadow %d %d addend %d\n", frame, i + 1, k, base + k * 64, d, s->channel[i].level, s->channel[i].index, s->channel[i].next - units, s->channel[i].state, s->channel[i].count, gb->apu.samples[i], i < 2 ? gb->apu.square_channels[i].current_sample_index : gb->apu.wave_channel.current_sample_index, i < 2 ? gb->apu.square_channels[i].sample_countdown : i == 2 ? gb->apu.wave_channel.sample_countdown : gb->apu.noise_channel.counter_countdown, gb->apu.noise_channel.lfsr, gb->apu.noise_channel.counter, 2048 - s->channel[0].period, gb->apu.square_channels[0].sample_length, s->shadow, gb->apu.shadow_sweep_sample_length, gb->apu.sweep_length_addend); }
                last[i] = frame;
            }
        }
        sound_mix(s, units, out);
        memmove(theirs[i], theirs[i] + n, 3 * sizeof theirs[i][0]); memset(theirs[i] + 3, 0, n * sizeof theirs[i][0]);
        if (((s->regs[0x16] >> i) & 1) != gb->apu.is_active[i]) heard[i]++;
    }
    static bool noise_told; channel_t *c = &ours[3].channel[3];
    if (!noise_told && (c->count != gb->apu.noise_channel.counter || (c->running && c->next - units != gb->apu.noise_channel.counter_countdown))) {
        noise_told = true; printf("frame %d noise count %04x next %d running %d, theirs %04x %d %d\n", frame, c->count, c->next - units, c->running, gb->apu.noise_channel.counter, gb->apu.noise_channel.counter_countdown, gb->apu.noise_counter_active || gb->apu.noise_background_counter_active);
    }
    total += n; base += n * 64;
}
// WRITES=N in the environment: writes to the picture registers during phase 3 of frame N, and how far the line was
static long writes = -1; static int frame_now;
static bool picture_write(GB_gameboy_t *gb, uint16_t at, uint8_t value) {
    if (frame_now == writes && at >= 0xFF40 && at < 0xFF6C && at != 0xFF46 && (gb->io_registers[GB_IO_STAT] & 3) == 3 && gb->current_line < 144)
        printf("WRITE line %d x %d place %d %04x %02x to %02x pc %04x\n", gb->current_line, gb->lcd_x, (int8_t)gb->position_in_line, at, gb->io_registers[at & 255], value, gb->pc);
    return true;
}
int main(int argc, char **argv) {
    if (getenv("WRITES")) writes = atol(getenv("WRITES"));
    static GB_gameboy_t gb;
    FILE *f = fopen(argv[1], "rb"); static uint8_t rom[8 << 20]; size_t size = fread(rom, 1, sizeof rom, f);
    bool color = rom[0x143] & 0x80; if (argc > 5) color = atoi(argv[5]);
    sound = argv[2][1] == 'o'; mode = argv[2][0] == 'i' ? 3 : argv[2][0] == 't' ? 1 : argv[2][1] == 'u' ? 2 : 0;
    steady = mode || argv[2][0] == 'f'; first = strtoul(argv[3], 0, 0); count = every = strtoul(argv[4], 0, 0);
    GB_init(&gb, color ? GB_MODEL_CGB_E : GB_MODEL_DMG_B);
    GB_set_rgb_encode_callback(&gb, encode); GB_set_vblank_callback(&gb, vblank);
    GB_set_color_correction_mode(&gb, GB_COLOR_CORRECTION_DISABLED); GB_set_pixels_output(&gb, pixels);
    static const GB_palette_t gray = {{{0x00,0x00,0x00},{0x55,0x55,0x55},{0xAA,0xAA,0xAA},{0xFF,0xFF,0xFF},{0xFF,0xFF,0xFF}}};
    GB_set_palette(&gb, &gray); GB_set_emulate_joypad_bouncing(&gb, false);
    if (sound) { GB_set_sample_rate(&gb, 2097152); GB_apu_set_sample_callback(&gb, unit); GB_set_write_memory_callback(&gb, written); for (int i = 0; i < 4; i++) sound_start(&ours[i], 0, color); }
    GB_load_rom_from_buffer(&gb, rom, size);
    // A start-up program of our own. It switches the LCD on, and 0100 is reached when line 0 of the next picture starts
    static uint8_t boot[0x900]; int n = color ? 2505 : 2506, at = 0; uint8_t way[] = { 0x3E, 0x91, 0xE0, 0x40, 0x11, n, n >> 8, 0x1B, 0x7A, 0xB3, 0x20, 0xFB };
    memcpy(boot, way, at = sizeof way); at += color ? 4 : 2; memcpy(boot + at, (uint8_t[]){ 0xC3, color ? 0xF8 : 0xFC, 0 }, 3);
    boot[0xFC] = 0x3E; boot[0xFD] = 0x01; boot[0xFE] = 0xE0; boot[0xFF] = 0x50;
    if (color) { memcpy(boot + 0xF8, (uint8_t[]){0x3E, 0x80, 0xE0, 0x4C, 0x3E, 0x11, 0xE0, 0x50}, 8); }
    GB_load_boot_rom_from_buffer(&gb, boot, color ? 0x900 : 0x100);
    while (gb.pc != 0x100) GB_run(&gb);
    if (sound) compare(&gb, -1);
    memset(gb.ram, 0, gb.ram_size); memset(gb.vram, 0, gb.vram_size); memset(gb.oam, 0, sizeof gb.oam); memset(gb.hram, 0, sizeof gb.hram); if (gb.mbc_ram) memset(gb.mbc_ram, 0xFF, gb.mbc_ram_size); GB_set_rtc_mode(&gb, GB_RTC_MODE_ACCURATE); gb.rtc_cycles = 0; memset(&gb.rtc_real, 0, sizeof gb.rtc_real); memset(&gb.rtc_latched, 0, sizeof gb.rtc_latched);
    static const uint8_t regs[][2] = { {0x26, 0xF1}, {0x24, 0x77}, {0x25, 0xF3}, {0x10, 0x80}, {0x11, 0xBF}, {0x12, 0xF3}, {0x47, 0xFC}, {0x48, 0xFF}, {0x49, 0xFF} };
    for (int i = 0; i < sizeof regs / 2; i++) GB_write_memory(&gb, 0xFF00 + regs[i][0], regs[i][1]);
    gb.af = color ? 0x1180 : 0x01B0; gb.bc = color ? 0 : 0x0013; gb.de = color ? 0xFF56 : 0x00D8; gb.hl = color ? 0x000D : 0x014D; gb.sp = 0xFFFE;
    GB_write_memory(&gb, 0xFF0F, 0xE1); GB_write_memory(&gb, 0xFF04, 0);
    GB_set_execution_callback(&gb, step); pictures = 0;
    now = 0; unsigned long long target = 144 * 114 * 8ull;
    if (writes >= 0) GB_set_write_memory_callback(&gb, picture_write);
    int frames = mode ? 1 << 30 : first;
    if (argv[2][0] == 'f') {        // As src/many.c
        uint32_t path = 0; int size = color ? 0x8000 : 0x2000;
        for (int n = 0; n < frames; n++) {
            uint8_t p = pad(n); while (now < target - gb.halted * (gb.cgb_double_speed ? 4 : 8)) now += run(&gb);      // Asleep, it sees a button only after its next cycle
            GB_set_key_mask(&gb, p >> 4 | p << 4); target += 17556 * 8;
            while (now < target - 9000 * 8) now += run(&gb);
            uint32_t of[] = { gb.pc, gb.af, gb.bc, gb.de, gb.hl, gb.sp }; for (int i = 0; i < 6; i++) path = path * 31 + of[i];
            if (n % every != every - 1) continue;
            uint32_t ram = 0, video = 0;
            for (int i = 0; i < size; i++) ram = ram * 31 + gb.ram[i];
            for (int i = 0; i < 127; i++) ram = ram * 31 + gb.hram[i];
            for (int i = 0; i < (color ? 0x4000 : 0x2000); i++) video = video * 31 + gb.vram[i];
            printf("F %d %08x %08x %08x\n", n, path, ram, video);
        }
        return 0;
    }
    for (int n = 0; n < frames; n++, target += 17556 * 8) {
        uint8_t p = pad(n); frame_now = n; GB_set_key_mask(&gb, p >> 4 | p << 4);
        while (now < target - (steady && gb.halted ? gb.cgb_double_speed ? 4 : 8 : 0)) { now += run(&gb); if (mode == 1 && instructions >= first + count) return 0; if (mode >= 2 && instructions >= first) return 0; }
        if (sound) { compare(&gb, n); continue; }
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
    if (sound) for (int i = 0; i < 4; i++) printf("SOUND channel %d same %lu of %lu, worst %d of 7680, error %.5f, NR52 differs %lu of %d frames, events %lu late %lu\n", i + 1, same[i], total, worst[i], power_of[i] ? sqrt(error[i] / power_of[i]) : 0, heard[i], frames, events, late_events);
}
