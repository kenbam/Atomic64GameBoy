#include <libdragon.h>
#include <stdlib.h>
#include <string.h>
#include "gb.h"

extern char GB_DO_READ_NOP[], GB_DO_WRITE_NOP[], GB_DO_READ_FF[], GB_DO_WRITE_FF[], GB_WRITE_ROM_BANK[], mbc3ReadTimer[], mbc3WriteTimer[];
extern char GB_DO_READ_MBC2[], GB_DO_WRITE_MBC2[];
uint32_t gInstructions;
uint32_t gStatReads;
#if COUNT > 1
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
static void map_rom(mem_t *m, int page, const uint8_t *at) {
    for (int i = 0; i < 4; i++, page++, at += 0x1000) {
        if (m->page[page] == at) continue;
        m->page[page] = (uint8_t *)at; m->read[page] = routine(0, page, (uint8_t *)at); m->write[page] = GB_WRITE_ROM_BANK;
    }
}
void map_flat(mem_t *m, int page, uint8_t *at) {
    m->page[page] = at; m->read[page] = routine(0, page, at); m->write[page] = routine(1, page, at);
}
static void map_cart(mem_t *m, int bank) {
    uint8_t *at = m->cart_ram + (m->ram_banks ? bank & (m->ram_banks - 1) : 0) * 0x2000;
    for (int i = 0; i < 2; i++, at += 0x1000) {
        if (!m->ram_off && m->ram_banks) map_flat(m, 0xA + i, at);
        else m->page[0xA + i] = at, m->read[0xA + i] = GB_DO_READ_NOP, m->write[0xA + i] = GB_DO_WRITE_NOP;
    }
}
static const uint8_t *rom_bank(mem_t *m, int bank) { return m->rom + (bank & (m->rom_banks - 1)) * 0x4000; }

static void bank_none(mem_t *m, int addr, int value) {}
static void bank_mbc1(mem_t *m, int addr, int value) {
    switch (addr >> 13) {
        case 0: m->ram_off = (value & 15) != 10; break;
        case 1: m->rom_low = value & 31; break;
        case 2: m->rom_high = value & 3; break;
        case 3: m->ram_select = value & 1; break;
    }
    map_rom(m, 0, rom_bank(m, m->ram_select ? m->rom_high << 5 : 0));
    map_rom(m, 4, rom_bank(m, m->rom_high << 5 | (m->rom_low ? m->rom_low : 1)));
    if (addr < 0x2000 || addr >= 0x4000) map_cart(m, m->ram_select ? m->rom_high : 0);
}
static void bank_mbc2(mem_t *m, int addr, int value) {
    if (addr >= 0x4000) return;
    if (addr & 0x100) { m->rom_low = value & 15; map_rom(m, 4, rom_bank(m, m->rom_low ? m->rom_low : 1)); return; }
    m->ram_off = (value & 15) != 10;
    for (int i = 0xA; i < 0xC; i++) m->page[i] = m->cart_ram, m->read[i] = m->ram_off ? GB_DO_READ_NOP : GB_DO_READ_MBC2, m->write[i] = m->ram_off ? GB_DO_WRITE_NOP : GB_DO_WRITE_MBC2;
}
static void bank_mbc3(mem_t *m, int addr, int value) {
    switch (addr >> 13) {
        case 0: m->ram_off = (value & 15) != 10; break;
        case 1: m->rom_low = value & 127; map_rom(m, 4, rom_bank(m, m->rom_low ? m->rom_low : 1)); return;
        case 2: m->ram_select = value; break;
        case 3: return; // The clock is not part of this bench
    }
    if (m->ram_select < 8 || m->ram_off) map_cart(m, m->ram_select & 3);
    else for (int i = 0xA; i < 0xC; i++) m->read[i] = mbc3ReadTimer, m->write[i] = mbc3WriteTimer;
}
static void bank_mbc5(mem_t *m, int addr, int value) {
    switch (addr >> 12) {
        case 0: case 1: m->ram_off = (value & 15) != 10; map_cart(m, m->ram_select); return;
        case 2: m->rom_low = value; break;
        case 3: m->rom_high = value & 1; break;
        case 4: case 5: m->ram_select = value & 15; map_cart(m, m->ram_select); return;
        default: return;
    }
    map_rom(m, 4, rom_bank(m, m->rom_high << 8 | m->rom_low));
}

void map_vram(mem_t *m) { m->write[8] = code[1][8]; m->write[9] = code[1][9]; }
void setVRAMBank(mem_t *m, int bank) {
    void *write = m->write[8];
    for (int i = 0; i < 2; i++) map_flat(m, 8 + i, m->vram + (bank & 1) * 0x2000 + i * 0x1000);
    if (write && write != code[1][8]) m->write[8] = m->write[9] = write;    // Lines still wait for the RSP
}
void setInternalRamBank(mem_t *m, int bank) {
    bank &= 7; if (!bank) bank = 1;
    map_flat(m, 0xD, m->wram + bank * 0x1000);
    m->page[0xF] = m->wram + bank * 0x1000;
}
void setSoundRegister(mem_t *m, int clocks, int addr, int value) { REG(m, addr) = value; }
void tickAudio(mem_t *m, int clocks) {}
void unloadBIOS(mem_t *m) {}
int useDebugger(cpu_t *cpu, mem_t *m) { return 0; }
void debugInfo(char *text) {}

void cpu_reset(cpu_t *cpu) {
    memset(cpu, 0, sizeof *cpu);
    cpu->next_timer = cpu->next_screen = cpu->next_interrupt = ~0u;
    cpu->next_event = sizeof cpu->events;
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
    cpu->cycles -= part;
    if (cpu->next_timer != ~0u) cpu->next_timer -= part;
    for (int i = cpu->next_event / 4; i < 16; i++) cpu->events[i] -= part << 8;
}

// State after the boot ROM of the first Game Boy, or of the Color for its games
int gb_start(cpu_t *cpu, mem_t *m, const uint8_t *rom, size_t size) {
    memset(m, 0, sizeof *m); cpu_reset(cpu);
    static const uint8_t ram_banks[8] = { 0, 1, 1, 4, 16, 8 };
    int type = rom[0x147];
    m->rom = rom; m->rom_banks = size / 0x4000; m->ram_banks = ram_banks[rom[0x149] & 7]; m->ram_off = 1;
    m->bank = type == 0 ? bank_none : type <= 3 ? bank_mbc1 : type <= 6 ? bank_mbc2 : type >= 0x0F && type <= 0x13 ? bank_mbc3 : type >= 0x19 && type <= 0x1E ? bank_mbc5 : NULL;
    if (!m->bank || m->rom_banks & (m->rom_banks - 1)) return 0;
    if (!(m->cart_ram = calloc(16, 0x2000))) return 0;
    map_rom(m, 0, rom); map_rom(m, 4, rom + 0x4000);
    setVRAMBank(m, 0); map_cart(m, 0);
    map_flat(m, 0xC, m->wram); map_flat(m, 0xE, m->wram);
    m->read[0xF] = GB_DO_READ_FF; m->write[0xF] = GB_DO_WRITE_FF;
    setInternalRamBank(m, 1);
    cpu->a = 0x01; cpu->f = 0xB0; cpu->c = 0x13; cpu->e = 0xD8; cpu->h = 0x01; cpu->l = 0x4D; cpu->sp = 0xFFFE; cpu->pc = 0x100;
    if (rom[0x143] & 0x80) { cpu->color = m->color_game = 1; cpu->a = 0x11; cpu->f = 0x80; cpu->c = 0; cpu->d = 0xFF; cpu->e = 0x56; cpu->h = 0; cpu->l = 0x0D; memset(m->colors, 0xFF, sizeof m->colors); }
    static const uint8_t regs[][2] = { {0x00, 0xCF}, {0x02, 0x7E}, {0x07, 0xF8}, {0x0F, 0xE1}, {0x10, 0x80}, {0x11, 0xBF}, {0x12, 0xF3}, {0x14, 0xBF}, {0x24, 0x77}, {0x25, 0xF3}, {0x26, 0xF1}, {0x40, 0x91}, {0x41, 0x81}, {0x47, 0xFC}, {0x48, 0xFF}, {0x49, 0xFF}, {0x55, 0xFF} };
    for (int i = 0; i < sizeof regs / 2; i++) REG(m, 0xFF00 + regs[i][0]) = regs[i][1];
    gb_pad(m, 0);
    cpu_event(cpu, 0, 3);   // The first line starts
    return 1;
}
// Bits: A, B, Select, Start, Right, Left, Up, Down
void gb_pad(mem_t *m, uint8_t pressed) { REG(m, 0xFF03) = ~(pressed >> 4 | pressed << 4); }
