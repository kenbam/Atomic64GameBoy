#include "battery.h"
#include <string.h>

enum { PIECE = 0x800, QUIET = 45, LONGEST = 1800, SECOND = 1048576, STOPPED = 0x40 };       // Frames
save_t gSave; uint32_t gSavesWritten;
static battery_t state; static uint8_t seen[SAVE_MOST] __attribute__((aligned(16)));
static uint32_t place, last_now, part; static int quiet, waiting; static uint64_t when; static uint8_t *memory; static uint32_t memory_size;

static void clock_from(mem_t *m, const uint8_t *c) {
    // The menu fills a short file up with FF. Some PC emulators leave the clock out, others only have 4 bytes for the time.
    int filled = 0; while (filled < SAVE_CLOCK && c[SAVE_CLOCK - 1 - filled] == 0xFF) filled++;
    if (filled == SAVE_CLOCK) return;
    for (int i = 0; i < 5; i++) m->clock.now[i] = c[i * 4], m->clock.latched[i] = c[20 + i * 4];
    when = 0; for (int i = 7; i >= 0; i--) when = when << 8 | (filled >= 4 && i > 3 ? 0 : c[40 + i]);
}
static void clock_to(mem_t *m, uint32_t now, uint8_t *c) {
    clock_run(m, now); memset(c, 0, SAVE_CLOCK);
    for (int i = 0; i < 5; i++) c[i * 4] = m->clock.now[i], c[20 + i * 4] = m->clock.latched[i];
    for (int i = 0; i < 8; i++) c[40 + i] = when >> i * 8;
}

battery_t battery_start(mem_t *m, const uint8_t *rom, const save_chip_t *chip, uint64_t today) {
    memory = m->cart_ram; memory_size = m->ram_size; when = 0; place = quiet = waiting = last_now = part = gSavesWritten = 0;
    if (!m->battery || (!memory_size && !m->has_clock)) return state = BATTERY_NONE;
    if (memory_size > SAVE_MOST) return state = BATTERY_BIG;
    if (!chip) return state = BATTERY_NO_CHIP;
    uint32_t game = 0; for (int i = 0x134; i < 0x150; i++) game = game * 31 + rom[i];      // The header has the title and the sum of the game
    if (save_open(&gSave, chip, game, memory_size, m->has_clock) == SAVE_UNKNOWN) return state = BATTERY_FOREIGN;
    if (gSave.kind == SAVE_FOUND || gSave.kind == SAVE_PLAIN) {
        memcpy(memory, gSave.data, memory_size);
        if (m->has_clock) { clock_from(m, gSave.data + memory_size); if (today && when && today > when) clock_add(m, today - when); }
    }
    if (gSave.kind == SAVE_PLAIN) return state = BATTERY_PLAIN;
    if (today) when = today;
    memcpy(seen, memory, memory_size);
    if (!memory_size) waiting = 1;      // Only a clock: written now and then
    return state = BATTERY_KEPT;
}

void battery_idle(void) { if (state == BATTERY_KEPT && gSave.step && !save_step(&gSave) && !gSave.failed) gSavesWritten++; }
void battery_frame(mem_t *m, uint32_t now) {
    if (state != BATTERY_KEPT) return;
    part += now - last_now; last_now = now; if (part >= SECOND) { part -= SECOND; if (when) when++; }
    if (gSave.step) { battery_idle(); return; }
    if (memory_size) {
        uint32_t size = memory_size < PIECE ? memory_size : PIECE;
        if (memcmp(seen + place, memory + place, size)) { memcpy(seen + place, memory + place, size); quiet = 0; if (!waiting) waiting = 1; }
        if ((place += size) >= memory_size) place = 0;
    }
    if (!waiting) return;
    waiting++;
    // Every piece has to be looked at once more without a change. Some games never stop writing
    if (waiting < LONGEST && (!memory_size || ++quiet < QUIET)) return;
    memcpy(gSave.data, memory, memory_size); memcpy(seen, memory, memory_size);
    if (m->has_clock) clock_to(m, now, gSave.data + memory_size);
    save_begin(&gSave); quiet = 0; waiting = memory_size ? 0 : 1;
}
