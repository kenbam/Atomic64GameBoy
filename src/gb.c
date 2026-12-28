#include <libdragon.h>
#include <stdlib.h>
#include <string.h>
#include "gb.h"

extern char GB_DO_READ_NOP[], GB_DO_WRITE_NOP[], GB_DO_READ_FF[], GB_DO_WRITE_FF[], GB_WRITE_ROM_BANK[];
uint32_t gInstructions;
uint32_t gStatReads;
uint32_t gHaltEnd = ~0u, gEnableEnd = ~0u; // The cycle after the last HALT, and after the last EI that changed something
#if COUNT == 3
uint32_t gHalfCycle;
#endif
#if COUNT == 2
uint32_t gProfile[0x10001];
#endif

// One small routine per page: address in $t4, value in $v0 (read) or $t5 (write).
static uint32_t code[2][16][8] __attribute__((aligned(32)));

static void *routine(int write, int page, uint8_t *at) {
    uint32_t base = (uint32_t)at - page * 0x1000, *c = code[write][page], *u = UncachedAddr(c);
    u[0] = 0x3C010000 | (base + 0x8000) >> 16;                      // lui $at, hi
    u[1] = 0x002C0821;                                              // addu $at, $at, $t4
    u[2] = 0x03E00008;                                              // jr $ra
    u[3] = (write ? 0xA02D0000 : 0x90220000) | (base & 0xFFFF);     // sb $t5 / lbu $v0, lo($at)
    inst_cache_hit_invalidate(c, 32);
    return c;
}
void map_rom(mem_t *m, int page, const uint8_t *at) {
    for (int i = 0; i < 4; i++, page++, at += 0x1000) {
        if (m->page[page] == at) continue;
        m->page[page] = (uint8_t *)at; m->read[page] = routine(0, page, (uint8_t *)at); m->write[page] = GB_WRITE_ROM_BANK;
    }
}
void map_flat(mem_t *m, int page, uint8_t *at) {
    m->page[page] = at; m->read[page] = routine(0, page, at); m->write[page] = routine(1, page, at);
}
vram_marks_t gVramChanged[2] __attribute__((aligned(16))); uint8_t *gVramMarks = gVramChanged[0].block;     // For picture.c
void setVRAMBank(mem_t *m, int bank) {
    void *write = m->write[8];
    for (int i = 0; i < 2; i++) map_flat(m, 8 + i, m->vram + (bank & 1) * 0x2000 + i * 0x1000);
    if (write && write != code[1][8]) m->write[8] = m->write[9] = write;    // picture.c looks at the writes
    gVramMarks = gVramChanged[bank & 1].block;
}
void setInternalRamBank(mem_t *m, int bank) {
    bank &= 7; if (!bank) bank = 1;
    map_flat(m, 0xD, m->wram + bank * 0x1000);
    m->page[0xF] = m->wram + bank * 0x1000;
}
// The clocks are those of the slow CPU, two steps of the sound each.
sound_t gSound; uint32_t gSoundTicks;
#if SOUND
void tickAudio(mem_t *m, int clocks) { sound_run(&gSound, clocks * 2); REG(m, 0xFF26) = gSound.regs[0x16]; }
void setSoundRegister(mem_t *m, int clocks, int addr, int value) {
    uint32_t start = TICKS_READ();
    if (addr == 0xFF04) sound_div(&gSound, clocks * 2);
    else { sound_write(&gSound, clocks * 2, addr, value); memcpy(&REG(m, 0xFF10), gSound.regs, sizeof gSound.regs); }
    gSoundTicks += TICKS_READ() - start;
}
#else
void tickAudio(mem_t *m, int clocks) {}
void setSoundRegister(mem_t *m, int clocks, int addr, int value) { if (addr != 0xFF04) REG(m, addr) = value; }
#endif
void unloadBIOS(mem_t *m) {}
void debugInfo(char *text) {}

void cpu_reset(cpu_t *cpu) {
    memset(cpu, 0, sizeof *cpu);
    cpu->next_timer = cpu->next_screen = cpu->next_interrupt = ~0u;
    cpu->next_event = sizeof cpu->events; gHaltEnd = gEnableEnd = ~0u;
}
void cpu_event(cpu_t *cpu, uint32_t cycle, int type) {
    uint32_t event = cycle << 8 | type; int i = cpu->next_event / 4 - 1;
    for (; i < 15 && cpu->events[i + 1] <= event; i++) cpu->events[i] = cpu->events[i + 1];
    cpu->events[i] = event; cpu->next_event -= 4;
}
// The events have 24 bits for the time.
void cpu_wrap(cpu_t *cpu) {
    const uint32_t part = 0x800000;
    if (cpu->cycles < part) return;
    cpu->cycles -= part; gHaltEnd -= part; gEnableEnd -= part;
    if (cpu->next_timer != ~0u) cpu->next_timer -= part;
    for (int i = cpu->next_event / 4; i < 16; i++) cpu->events[i] -= part << 8;
}

// State after the boot ROM of the first Game Boy, or of the Color for its games
int gb_start(cpu_t *cpu, mem_t *m, const uint8_t *rom, size_t size) {
    memset(m, 0, sizeof *m); cpu_reset(cpu);
    if (!cart_insert(m, rom, size)) return 0;
    setVRAMBank(m, 0);
    map_flat(m, 0xC, m->wram); map_flat(m, 0xE, m->wram);
    m->read[0xF] = GB_DO_READ_FF; m->write[0xF] = GB_DO_WRITE_FF;
    setInternalRamBank(m, 1);
    cpu->a = 0x01; cpu->f = 0xB0; cpu->c = 0x13; cpu->e = 0xD8; cpu->h = 0x01; cpu->l = 0x4D; cpu->sp = 0xFFFE; cpu->pc = 0x100;
    if (rom[0x143] & 0x80) { cpu->color = m->color_game = 1; cpu->a = 0x11; cpu->f = 0x80; cpu->c = 0; cpu->d = 0xFF; cpu->e = 0x56; cpu->h = 0; cpu->l = 0x0D; REG(m, 0xFF4D) = 0x7E; memset(m->colors, 0xFF, sizeof m->colors); }
    static const uint8_t regs[][2] = { {0x00, 0xCF}, {0x02, 0x7E}, {0x07, 0xF8}, {0x0F, 0xE1}, {0x10, 0x80}, {0x11, 0xBF}, {0x12, 0xF3}, {0x14, 0xBF}, {0x24, 0x77}, {0x25, 0xF3}, {0x26, 0xF1}, {0x40, 0x91}, {0x41, 0x81}, {0x47, 0xFC}, {0x48, 0xFF}, {0x49, 0xFF}, {0x55, 0xFF} };
    for (int i = 0; i < sizeof regs / 2; i++) REG(m, 0xFF00 + regs[i][0]) = regs[i][1];
    gb_pad(cpu, m, 0);
    *(int16_t *)&REG(m, 0xFF08) = -4; // DIV counts from cycle 0. A read sees the cycle after its own
#if SOUND
    sound_start(&gSound, 0, cpu->color);
    static const uint8_t sound[][2] = { {0x26, 0xF1}, {0x24, 0x77}, {0x25, 0xF3}, {0x10, 0x80}, {0x11, 0xBF}, {0x12, 0xF3} };
    for (int i = 0; i < sizeof sound / 2; i++) setSoundRegister(m, 0, 0xFF00 + sound[i][0], sound[i][1]);
#endif
    cpu_event(cpu, 0, 3);   // The first line starts
    return 1;
}
// Bits: A, B, Select, Start, Right, Left, Up, Down
void gb_pad(cpu_t *cpu, mem_t *m, uint8_t pressed) {
    enum { STOPPED = 1, INTERRUPT = 6, JOYPAD = 0x10 };     // As in asm/memory.inc
    uint8_t state = ~(pressed >> 4 | pressed << 4), was = REG(m, 0xFF00), now = was | 0xCF;
    if (!(was & 0x10)) now &= state | 0xF0;
    if (!(was & 0x20)) now &= state >> 4 | 0xF0;
    REG(m, 0xFF03) = state; REG(m, 0xFF00) = now;
    if (cpu->stop == STOPPED && (now & 15) != 15) cpu->stop = 0;
    if (!(was & ~now & 15) || REG(m, 0xFF0F) & JOYPAD) return;
    REG(m, 0xFF0F) |= JOYPAD;
    if (REG(m, 0xFFFF) & JOYPAD) { cpu->stop = 0; cpu_event(cpu, cpu->cycles, INTERRUPT); }
}
