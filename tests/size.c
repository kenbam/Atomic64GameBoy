// A save file of another size, or from another program: through the menu's own code into the save memory, a start, a save by
// the game, and back into the file. Needs a copy of the menu's source, see rig/size.sh.
#include "../src/battery.h"
#include "menu/emulator_save.h"
#include "utils/blank_save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t flash[SAVE_SIZE], file[SAVE_SIZE * 2], back[SAVE_SIZE * 2], ram[SAVE_MOST], rom[0x8000]; static int changes, bad;
static void rd(uint32_t at, void *to, uint32_t n) { memcpy(to, flash + at, n); }
static void er(int sector) { changes++; memset(flash + sector * SAVE_SECTOR, 0xFF, SAVE_SECTOR); }
static bool no(void) { return false; }
static void wr(int page, const void *from) { changes++; for (int i = 0; i < SAVE_PAGE; i++) flash[page * SAVE_PAGE + i] &= ((const uint8_t *)from)[i]; }
static const save_chip_t chip = { rd, er, no, wr };
static long read_file_at(const char *name, uint8_t *to) { FILE *f = fopen(name, "rb"); if (!f) return -1; long n = fread(to, 1, SAVE_SIZE * 2, f); fclose(f); return n; }
static void write_file_at(const char *name, const uint8_t *from, long n) { FILE *f = fopen(name, "wb"); fwrite(from, 1, n, f); fclose(f); }
#define CHECK(x) ((x) ? 0 : (bad++, printf("   line %d: %s\n", __LINE__, #x)))
enum { DAY = 86400, NOW = 1790000000 };
typedef enum { REFUSED, FOREIGN, PLAIN, KEPT } end_t;

static mem_t m; uint32_t gInstructions;
char GB_DO_READ_NOP[1], GB_DO_WRITE_NOP[1], GB_DO_READ_MBC2[1], GB_DO_WRITE_MBC2[1], CLOCK_READ[1], CLOCK_WRITE[1], CART_READ_2K[1], CART_WRITE_2K[1];     // For src/cart.c
// The menu, then the player. later: what the game writes, NULL for nothing
static uint8_t was[SAVE_MOST];       // What the game found
static end_t start(int ram_size, bool clock, bool save) {
    changes = 0;
    if (!emulator_save_grow("a.sav", SAVE_SIZE) || !blank_save_make_if_missing("a.sav", SAVE_SIZE)) return REFUSED;
    CHECK(read_file_at("a.sav", back) == SAVE_SIZE); memcpy(flash, back, SAVE_SIZE);
    memset(&m, 0, sizeof m); memset(ram, 0, sizeof ram); m.cart_ram = ram; m.ram_size = ram_size; m.has_clock = clock; m.battery = true;
    battery_t b = battery_start(&m, rom, &chip, NOW); memcpy(was, ram, sizeof ram); if (b != BATTERY_KEPT) save = true;      // It must not write even then
    if (save) { uint32_t now = 0; for (int i = 0; i < 4000; i++) { if (i == 3) for (int k = 0; k < ram_size; k += 97) ram[k] ^= 0x5A; battery_frame(&m, now += 17556 * 1); battery_idle(); } write_file_at("a.sav", flash, SAVE_SIZE); }
    return b == BATTERY_FOREIGN ? FOREIGN : b == BATTERY_PLAIN ? PLAIN : KEPT;
}
// Real files, which are never in the repository: size FILE... All must be left alone, or empty
static int real(int n, char **names) {
    static const int sizes[] = { 0x200, 0x800, 0x2000, 0x8000 }; static const char *ends[] = { "refused by the menu", "not ours", "plain", "ours or empty" };
    for (int f = 0; f < n; f++) {
        long k = read_file_at(names[f], file); int used = 0; for (long i = 0; i < k; i++) used += file[i] != 0xFF;
        for (int g = 0; g < 8; g++) {
            system("rm -f a.sav*"); write_file_at("a.sav", file, k); end_t end = start(sizes[g / 2], g & 1, true); long now = read_file_at("a.sav", back);
            if (used) { CHECK(end != KEPT && !changes); CHECK(!memcmp(back, file, k)); for (long i = k; i < now; i++) if (back[i] != 0xFF) { CHECK(0); break; } }
            else CHECK(end == KEPT && changes);
            if (used || !g) printf("file %d, %ld bytes, %d used, game with %d bytes%s: %s, %d changes\n", f, k, used, sizes[g / 2], g & 1 ? " and clock" : "", ends[end], changes);
        }
    }
    printf("REAL %d bad\n", bad); return bad != 0;
}
int main(int argc, char **argv) {
    if (argc > 1) return real(argc - 1, argv + 1);
    static const struct { const char *name; int size; bool clock; } games[] = { { "8 KB", 0x2000, 0 }, { "32 KB", 0x8000, 0 }, { "32 KB and clock", 0x8000, 1 }, { "MBC2", 0x200, 0 } };
    static const char *ends[] = { "refused by the menu", "not ours, nothing written", "loaded, nothing written", "loaded and kept" };
    for (int g = 0; g < 4; g++) {
        int size = games[g].size, all = size + games[g].clock * SAVE_CLOCK; printf("game with %s\n", games[g].name);
        for (int what = 0; what < 14; what++) {
            system("rm -f a.sav*"); memset(file, 0xFF, sizeof file); srand(what + g * 20);
            for (int i = 0; i < size; i++) file[i] = rand();
            uint8_t *c = file + size; long n = size; end_t want = PLAIN; const char *name = 0; bool old_clock = false, now_ours = false;
            if (games[g].clock) { memset(c, 0, SAVE_CLOCK); c[0] = 5; c[4] = 6; c[8] = 7; c[12] = 8; uint32_t t = NOW - DAY; for (int i = 0; i < 4; i++) c[40 + i] = t >> i * 8; }
            switch (what) {
            case 0: name = "no file"; n = -1; want = KEPT; break;
            case 1: name = "0 bytes"; n = 0; want = KEPT; break;
            case 2: name = "plain save from a PC"; break;
            case 3: name = "plain save with clock"; n = all; old_clock = true; break;
            case 4: name = "plain save with a clock of 44 bytes"; n = size + 44; old_clock = true; break;
            case 5: name = "half of a plain save"; n = size / 2; break;
            case 6: name = "1 byte"; n = 1; break;
            case 7: name = "ours, cut off after 65,600 bytes"; break;
            case 8: name = "ours, cut off in the log"; break;
            case 9: name = "ours with one byte more"; want = REFUSED; break;
            case 10: name = "256 KB"; n = SAVE_SIZE * 2; want = REFUSED; break;
            case 11: name = "128 KB plain, rest 00"; memset(file + size, 0, SAVE_SIZE - size); n = SAVE_SIZE; break;
            case 12: name = "gb64, short block"; memcpy(file, "GB64\0\0\0\2", 8); memset(file + size / 2, 0xFF, SAVE_SIZE - size / 2); n = SAVE_SIZE; want = FOREIGN; break;
            case 13: name = "gb64, long block"; for (int i = 0; i < 0x7000; i++) file[i] = rand(); memcpy(file, "GB64\0\0\0\2", 8); memset(file + 0x7000, 0xFF, SAVE_SIZE - 0x7000); n = SAVE_SIZE; want = FOREIGN; break;
            }
            if (what >= 7 && what <= 9) {      // A real one: started empty, saved once
                CHECK(start(size, games[g].clock, true) == KEPT); CHECK(changes); read_file_at("a.sav", file); n = what == 7 ? 65600 : what == 8 ? SAVE_LOG + 200 : SAVE_SIZE + 1; if (what == 9) file[SAVE_SIZE] = 1;
                system("rm -f a.sav*");
                if (what == 7) want = FOREIGN;      // The copy is not whole
                if (what == 8) want = KEPT, now_ours = true;      // The entry for the copy is, and both are the same
            }
            if (!games[g].clock && (what == 3 || what == 4)) continue;
            if (n >= 0) write_file_at("a.sav", file, n);
            end_t end = start(size, games[g].clock, false); uint8_t seen[SAVE_MOST]; memcpy(seen, was, size); int day = m.clock.now[3], hour = m.clock.now[2], flags = m.clock.now[4];
            printf("  %-38s %7ld bytes: %s\n", name, n, ends[end]); CHECK(end == want); CHECK(!changes);
            if (end == REFUSED) { CHECK(read_file_at("a.sav", back) == n && !memcmp(back, file, n)); CHECK(read_file_at("a.sav.bak", back) == -1); continue; }
            if (end >= PLAIN) { int known = n < 0 ? 0 : n < size ? n : size; CHECK(!memcmp(seen, file, known) || now_ours && !memcmp(seen, file, size)); for (int i = known; i < size; i++) if (n > 0 && seen[i] != 0xFF) { CHECK(0); break; } }
            if (games[g].clock && end >= PLAIN) CHECK(old_clock ? day == 9 && hour == 7 : now_ours || what == 8 || what == 11 || what == 7 || (!day && !flags));
            // What was in the file stays, in the file and in the copy that the menu makes of a short one
            if (n > 0 && n < SAVE_SIZE) CHECK(read_file_at("a.sav.bak", back) == n && !memcmp(back, file, n));
            if (want == PLAIN || want == FOREIGN) { CHECK(read_file_at("a.sav", back) == SAVE_SIZE && !memcmp(back, file, n)); continue; }
            CHECK(start(size, games[g].clock, true) == KEPT && changes); uint8_t left[SAVE_MOST]; memcpy(left, ram, size);
            CHECK(start(size, games[g].clock, false) == KEPT && !memcmp(ram, left, size));
        }
    }
    printf("SIZE %d bad\n", bad); return bad != 0;
}
