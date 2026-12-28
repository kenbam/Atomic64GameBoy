// The cartridge: which banks the CPU sees, and the clock.
#include "gb.h"
#include <malloc.h>
#include <string.h>

extern char GB_DO_READ_NOP[], GB_DO_WRITE_NOP[], GB_DO_READ_MBC2[], GB_DO_WRITE_MBC2[], CLOCK_READ[], CLOCK_WRITE[], CART_READ_2K[], CART_WRITE_2K[];

static void map_none(mem_t *m) {
    for (int i = 0xA; i < 0xC; i++) m->page[i] = m->cart_ram, m->read[i] = GB_DO_READ_NOP, m->write[i] = GB_DO_WRITE_NOP;
}
static void map_cart(mem_t *m, int bank) {
    if (m->ram_off || !m->ram_banks) { map_none(m); return; }
    uint8_t *at = m->cart_ram + (bank & (m->ram_banks - 1)) * 0x2000;
    if (m->ram_size == 0x800) for (int i = 0; i < 2; i++) { m->page[0xA + i] = at; m->read[0xA + i] = CART_READ_2K; m->write[0xA + i] = CART_WRITE_2K; }
    else for (int i = 0; i < 2; i++, at += 0x1000) map_flat(m, 0xA + i, at);
}
static const uint8_t *rom_bank(mem_t *m, int bank) { return m->rom + (bank & (m->rom_banks - 1)) * 0x4000; }

static void bank_none(mem_t *m, int addr, int value, uint32_t now) {}
static void bank_mbc1(mem_t *m, int addr, int value, uint32_t now) {
    switch (addr >> 13) {
        case 0: m->ram_off = (value & 15) != 10; break;
        case 1: m->rom_low = value & 31; break;
        case 2: m->rom_high = value & 3; break;
        case 3: m->ram_select = value & 1; break;
    }
    int shift = m->many_games ? 4 : 5, low = m->rom_low ? m->rom_low : 1;
    map_rom(m, 0, rom_bank(m, m->ram_select ? m->rom_high << shift : 0));
    map_rom(m, 4, rom_bank(m, m->rom_high << shift | (m->many_games && m->rom_low ? low & 15 : low)));
    if (addr < 0x2000 || addr >= 0x4000) map_cart(m, m->ram_select ? m->rom_high : 0);
}
static void bank_mbc2(mem_t *m, int addr, int value, uint32_t now) {
    if (addr >= 0x4000) return;
    if (addr & 0x100) { m->rom_low = value & 15; map_rom(m, 4, rom_bank(m, m->rom_low ? m->rom_low : 1)); return; }
    m->ram_off = (value & 15) != 10;
    for (int i = 0xA; i < 0xC; i++) m->page[i] = m->cart_ram, m->read[i] = m->ram_off ? GB_DO_READ_NOP : GB_DO_READ_MBC2, m->write[i] = m->ram_off ? GB_DO_WRITE_NOP : GB_DO_WRITE_MBC2;
}
static void bank_mbc3(mem_t *m, int addr, int value, uint32_t now) {
    switch (addr >> 13) {
        case 0: m->ram_off = (value & 15) != 10; break;
        case 1: m->rom_low = value & (m->rom_banks > 128 ? 255 : 127); map_rom(m, 4, rom_bank(m, m->rom_low ? m->rom_low : 1)); return;
        case 2: m->ram_select = value; break;
        case 3: clock_run(m, now); memcpy(m->clock.latched, m->clock.now, 5); return;
    }
    if (m->has_clock && m->ram_select & 8 && !m->ram_off) for (int i = 0xA; i < 0xC; i++) m->read[i] = CLOCK_READ, m->write[i] = CLOCK_WRITE;
    else if (m->has_clock && m->ram_select & 4 && m->ram_banks <= 4) map_none(m);
    else map_cart(m, m->ram_select & 7);
}
static void bank_mbc5(mem_t *m, int addr, int value, uint32_t now) {
    switch (addr >> 12) {
        case 0: case 1: m->ram_off = value != 10; map_cart(m, m->ram_select); return;     // The whole byte, the others look at four bits
        case 2: m->rom_low = value; break;
        case 3: m->rom_high = value & 1; break;
        case 4: case 5: m->ram_select = value & 15; map_cart(m, m->ram_select); return;
        default: return;
    }
    map_rom(m, 4, rom_bank(m, m->rom_high << 8 | m->rom_low));
}


// The clock counts the seconds of the emulated CPU.
enum { SECOND = 1048576, DAY_HIGH = 1, STOPPED = 0x40, CARRY = 0x80 };
static void clock_second(uint8_t *t) {
    t[0] = (t[0] + 1) & 63; if (t[0] != 60) return; t[0] = 0;
    t[1] = (t[1] + 1) & 63; if (t[1] != 60) return; t[1] = 0;
    t[2] = (t[2] + 1) & 31; if (t[2] != 24) return; t[2] = 0;
    if (++t[3]) return;
    if (t[4] & DAY_HIGH) t[4] |= CARRY;
    t[4] ^= DAY_HIGH;
}
void clock_run(mem_t *m, uint32_t now) {
    cart_clock_t *c = &m->clock;
    if (c->now[4] & STOPPED) { c->second = now - c->part; return; }
    while (now - c->second >= SECOND) { clock_second(c->now); c->second += SECOND; }
    c->part = now - c->second;
}
// The time while the game was off
void clock_add(mem_t *m, uint64_t seconds) {
    uint8_t *t = m->clock.now; if (t[4] & STOPPED) return;
    while (seconds && (t[0] > 59 || t[1] > 59 || t[2] > 23)) { clock_second(t); seconds--; }       // Numbers that no clock has
    if (!seconds) return;
    uint64_t all = seconds + t[0] + t[1] * 60 + t[2] * 3600, days = all / 86400 + t[3] + (t[4] & DAY_HIGH) * 256; uint32_t left = all % 86400;
    t[0] = left % 60; t[1] = left / 60 % 60; t[2] = left / 3600; t[3] = days; t[4] = (t[4] & CARRY) | (days > 511 ? CARRY : 0) | (days >> 8 & 1);
}
uint32_t gClockByte;
void clock_read(mem_t *m, uint32_t now, int addr) { int r = m->ram_select & 7; gClockByte = r < 5 ? m->clock.latched[r] : 0xFF; }
void clock_write(mem_t *m, uint32_t now, int addr, int value) {
    static const uint8_t mask[5] = { 63, 63, 31, 255, 0xC1 };
    int r = m->ram_select & 7; if (r > 4) return;
    clock_run(m, now); if (r == 0) { m->clock.second = now; m->clock.part = 0; }
    m->clock.now[r] = value & mask[r];
}

bool cart_insert(mem_t *m, const uint8_t *rom, size_t size) {
    static const uint8_t ram_banks[8] = { 0, 1, 1, 4, 16, 8 };
    int type = rom[0x147];
    m->rom = rom; m->rom_banks = size / 0x4000; m->ram_banks = ram_banks[rom[0x149] & 7]; m->ram_off = 1;
    if (!m->rom_banks || m->rom_banks & (m->rom_banks - 1)) return false;
    switch (type) {
        case 0x00: case 0x08: case 0x09: m->bank = bank_none; m->ram_off = 0; break;
        case 0x01 ... 0x03: m->bank = bank_mbc1; break;
        case 0x05: case 0x06: m->bank = bank_mbc2; break;
        case 0x0F ... 0x13: m->bank = bank_mbc3; m->has_clock = type < 0x11; break;
        case 0x19 ... 0x1E: m->bank = bank_mbc5; break;
        default: return false;
    }
    // A cartridge with several games has the same header in the first bank of the second game
    m->many_games = m->bank == bank_mbc1 && m->rom_banks == 64 && !memcmp(rom + 0x104, rom + 0x40104, 0x30);
    m->rom_low = 1;
    m->ram_size = m->bank == bank_mbc2 ? 0x200 : (rom[0x149] & 7) == 1 ? 0x800 : m->ram_banks * 0x2000;
    m->battery = type == 0x03 || type == 0x06 || type == 0x09 || type == 0x0F || type == 0x10 || type == 0x13 || type == 0x1B || type == 0x1E;
    if (!(m->cart_ram = malloc(16 * 0x2000))) return false;
    memset(m->cart_ram, 0xFF, 16 * 0x2000);     // Some games take 0xFF for a new cartridge
    map_rom(m, 0, rom); map_rom(m, 4, rom + 0x4000); map_cart(m, 0);
    return true;
}
