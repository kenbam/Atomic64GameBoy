#pragma once
#include <stdint.h>
#include <stddef.h>
#include "sound.h"

// Layout fixed by asm/memory.inc.
typedef struct {
    uint8_t a, f, b, c, d, e, h, l;
    uint16_t sp, pc;
    uint8_t stop, ime, color, until_frame;
    uint32_t cycles, next_timer, next_screen, next_interrupt, unscaled, next_event;
    uint32_t events[16];    // cycle << 8 | type, the soonest at next_event
} cpu_t;

typedef struct { uint8_t now[5], latched[5]; uint32_t second, part; } cart_clock_t;    // Seconds, minutes, hours, days, flags
typedef struct mem mem_t;
struct mem {
    uint8_t *page[16];
    void *read[16], *write[16];
    void *cart_write, *cart_read;
    void (*bank)(mem_t *, int addr, int value, uint32_t now);
    uint32_t pad;
    union { uint8_t misc[0x200]; struct { uint8_t oam[0xA0]; int rom_low, rom_high, ram_select, boot; uint64_t time; int ram_off; uint32_t clock_dirty; }; };
    uint8_t wram[0x8000];
    uint8_t *cart_ram;
    const uint8_t *rom;
    uint8_t vram[0x4000];
    uint16_t colors[64];
    // Ours, unknown to the assembly
    uint32_t rom_banks, ram_banks, ram_size;
    uint8_t color_game, has_clock, battery, many_games;
    cart_clock_t clock;
};
#define REG(m, addr) ((m)->misc[(addr) - 0xFE00])
_Static_assert(offsetof(mem_t, misc) == 0xD0 && offsetof(mem_t, wram) == 0x2D0 && offsetof(mem_t, vram) == 0x82D8 && offsetof(mem_t, colors) == 0xC2D8, "asm/memory.inc");
_Static_assert(offsetof(mem_t, time) == 0x180 && offsetof(mem_t, clock_dirty) == 0x18C && offsetof(mem_t, ram_select) == 0x178, "asm/memory.inc");
_Static_assert(offsetof(cpu_t, events) == 0x28, "asm/memory.inc");

enum { GB_LINE = 114, GB_FRAME = 154 * GB_LINE };
extern uint32_t gInstructions;
int cpu_run(cpu_t *cpu, mem_t *mem, int cycles, int flags);
void cpu_reset(cpu_t *cpu);
void cpu_event(cpu_t *cpu, uint32_t cycle, int type);
void cpu_wrap(cpu_t *cpu);
typedef struct { uint8_t block[0x200], group[0x10]; } vram_marks_t;     // What was written: each 16 bytes of a bank, each 512
extern vram_marks_t gVramChanged[2];
extern sound_t gSound; extern uint32_t gSoundTicks;  // Ticks spent on register writes
extern uint32_t gStatReads;         // Not zero once the game read STAT
void map_flat(mem_t *m, int page, uint8_t *at);
void map_rom(mem_t *m, int page, const uint8_t *at);    // 16 KB
bool cart_insert(mem_t *m, const uint8_t *rom, size_t size);
void clock_run(mem_t *m, uint32_t now);                // Brings the clock up to date, now is cpu.unscaled
void clock_add(mem_t *m, uint64_t seconds);
int gb_start(cpu_t *cpu, mem_t *m, const uint8_t *rom, size_t size);
void gb_pad(cpu_t *cpu, mem_t *m, uint8_t pressed);
