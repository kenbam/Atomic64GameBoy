#pragma once
#include <stdint.h>
#include <stddef.h>

// Layout fixed by asm/memory.inc.
typedef struct {
    uint8_t a, f, b, c, d, e, h, l;
    uint16_t sp, pc;
    uint8_t stop, ime, color, until_frame;
    uint32_t cycles, next_timer, next_screen, next_interrupt, unscaled, next_event;
    uint32_t events[16];    // cycle << 8 | type, the soonest at next_event
} cpu_t;

typedef struct mem mem_t;
struct mem {
    uint8_t *page[16];
    void *read[16], *write[16];
    void *cart_write, *cart_read;
    void (*bank)(mem_t *, int addr, int value);
    uint32_t pad;
    union { uint8_t misc[0x200]; struct { uint8_t oam[0xA0]; int rom_low, rom_high, ram_select, boot; uint64_t time; int ram_off; uint32_t clock_dirty; }; };
    uint8_t wram[0x8000];
    uint8_t *cart_ram;
    const uint8_t *rom;
    uint8_t vram[0x4000];
    uint16_t colors[64];
    // Ours, unknown to the assembly
    uint32_t rom_banks, ram_banks;
    uint8_t color_game;
};
#define REG(m, addr) ((m)->misc[(addr) - 0xFE00])
_Static_assert(offsetof(mem_t, misc) == 0xD0 && offsetof(mem_t, wram) == 0x2D0 && offsetof(mem_t, vram) == 0x82D8 && offsetof(mem_t, colors) == 0xC2D8, "asm/memory.inc");
_Static_assert(offsetof(mem_t, time) == 0x180 && offsetof(mem_t, clock_dirty) == 0x18C && offsetof(mem_t, ram_select) == 0x178, "asm/memory.inc");
_Static_assert(offsetof(cpu_t, events) == 0x28, "asm/memory.inc");

enum { GB_FRAME = 17556 };
extern uint32_t gInstructions;
int cpu_run(cpu_t *cpu, mem_t *mem, int cycles, int flags);
void cpu_reset(cpu_t *cpu);
void cpu_event(cpu_t *cpu, uint32_t cycle, int type);
void cpu_wrap(cpu_t *cpu);
void map_vram(mem_t *m);
extern uint32_t gStatReads;         // Not zero once the game read STAT
void map_flat(mem_t *m, int page, uint8_t *at);
int gb_start(cpu_t *cpu, mem_t *m, const uint8_t *rom, size_t size);
void gb_pad(mem_t *m, uint8_t pressed);
