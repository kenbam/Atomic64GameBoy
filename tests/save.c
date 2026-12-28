// Saves on a PC: the power goes off at every write, in the middle of it too, and content that isn't ours stays as it is.
#include "../src/save.h"
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t flash[SAVE_SIZE], before[SAVE_SIZE], old[SAVE_MOST + 48], new[SAVE_MOST + 48]; static save_t s; static jmp_buf off;
static long left = -1, cut, changes, checks, bad;
#define CHECK(x) (checks++, (x) ? 0 : (bad++ < 12 ? printf("line %d: %s, size %u, cut %ld/%ld\n", __LINE__, #x, s.size, at, part) : 0))
static void rd(uint32_t at, void *to, uint32_t n) { if (at + n > SAVE_SIZE) abort(); memcpy(to, flash + at, n); }
// left: how many changes still work. Of the next one, cut 0 to 3 quarters happen.
static bool last_one(void) { changes++; return left >= 0 && left-- == 0; }
static void er(int sector) { bool l = last_one(); memset(flash + sector * SAVE_SECTOR, 0xFF, l ? SAVE_SECTOR / 4 * cut : SAVE_SECTOR); if (l) longjmp(off, 1); }
static void wr(int page, const void *from) { bool l = last_one(); const uint8_t *f = from; for (int i = 0; i < (l ? 5 + 32 * cut : SAVE_PAGE); i++) flash[page * SAVE_PAGE + i] &= f[i]; if (l) longjmp(off, 1); }
static bool no(void) { return false; }
static const save_chip_t chip = { rd, er, no, wr };
static void fill(uint8_t *to, int n) { for (int i = 0; i < n; i++) to[i] = rand(); }
static void store(const uint8_t *from) { memcpy(s.data, from, s.size); if (save_begin(&s)) while (save_step(&s)) {} }

int main(void) {
    static const int sizes[] = { 0, 0x200, 0x800, 0x2000, 0x8000 }; long at = 0, part = 0;
    for (int z = 0; z < 5; z++) for (int clock = !sizes[z]; clock < 2; clock++) {
        int size = sizes[z], all = size + clock * 48;
        // Starts: empty, one save before, a log that is almost full, a full log and a damaged copy, all 00, a full log,
        // an almost full log and the power went off in the first place or at its entry
        for (int start = 0; start < 9; start++) {
            if (start == 1) continue;
            srand(z * 16 + start); fill(old, all); fill(new, all); left = -1; memset(flash, start == 5 ? 0 : 0xFF, sizeof flash);
            save_open(&s, &chip, 7, size, clock); bool empty = start == 0 || start == 5;
            if (start == 2) store(old);
            if (start == 3) for (int i = 0; i < 200; i++) { if (i % 64 == 63) fill(new, all), store(new); if (s.next_page + 2 > 128) { store(old); if (s.next_page + 2 > 128) break; } else store(old); }
            if (start == 4 || start >= 6) {
                while (s.next_page < (start <= 6 ? 127 : 123)) { fill(new, all); store(new); }
                if (start == 4) flash[SAVE_COPY + all / 2] ^= 4;
                if (start <= 6) memcpy(old, new, all);
                else {      // The last entry but one, or only half of the last one
                    changes = 0; store(old); CHECK(s.next_page == 125); left = changes - (start == 7 ? 2 : 1); cut = 0;
                    if (!setjmp(off)) store(old);
                    left = -1;
                }
            }
            memcpy(before, flash, sizeof flash); fill(new, all);
            save_open(&s, &chip, 7, size, clock); at = part = -1; CHECK(s.kind == (empty ? SAVE_NEW : SAVE_FOUND)); CHECK(empty || !memcmp(s.data, old, all));
            changes = 0; store(new); long n = changes; CHECK(!s.failed && !s.step); save_open(&s, &chip, 7, size, clock); CHECK(s.kind == SAVE_FOUND && !memcmp(s.data, new, all) && !memcmp(flash, new, all));
            long seen_old = 0, seen_new = 0;
            for (at = 0; at < n; at += all > 0x2000 && at > 12 && at < n - 12 && at % 32 ? 1 : 1) for (part = 0; part < 4; part++) {
                memcpy(flash, before, sizeof flash); save_open(&s, &chip, 7, size, clock); left = at; cut = part;
                if (!setjmp(off)) { store(new); CHECK(0); }
                left = -1; save_open(&s, &chip, 7, size, clock);
                bool is_new = s.kind == SAVE_FOUND && !memcmp(s.data, new, all), is_old = empty ? s.kind == SAVE_NEW : s.kind == SAVE_FOUND && !memcmp(s.data, old, all);
                CHECK(is_new || is_old); seen_new += is_new; seen_old += is_old;
                store(new); save_open(&s, &chip, 7, size, clock); CHECK(s.kind == SAVE_FOUND && !memcmp(s.data, new, all));
            }
            at = part = -2; CHECK(seen_old && seen_new);
        }
        // Not ours. Nothing may be written, whatever the game does
        for (int what = 0; what < 14; what++) for (int seed = 0; seed < 40; seed++) {
            srand(seed); memset(flash, seed & 1 ? 0 : 0xFF, sizeof flash); int game = 7;
            if (what == 0) memcpy(flash, "GB64\0\0\0\2", 8), fill(flash + 8, 500 + seed * 900);
            if (what == 1) fill(flash, sizeof flash);
            if (what == 2) fill(flash, all), flash[all + 128 + rand() % (SAVE_COPY - all - 128)] = 0x55;
            if (what == 3) fill(flash, all), flash[SAVE_COPY + rand() % (SAVE_SIZE - SAVE_COPY)] = 0x55;
            if (what >= 4 && what != 8 && what != 11) { memset(flash, 0xFF, sizeof flash); save_open(&s, &chip, 7, size, clock); fill(new, all); store(new); }
            if (what == 4) game = 8;
            if (what == 5) memcpy(flash, "GB64", 4);
            if (what == 6) fill(flash + SAVE_LOG, 300);
            if (what == 7) fill(flash + SAVE_LOG + 5 * SAVE_PAGE, 128);
            if (what == 8) fill(flash, all);                               // The plain file of another emulator
            if (what == 9) fill(flash, seed & 2 ? all : 100);                                           // The same put over ours
            if (what == 10) flash[rand() % all] ^= 1 << rand() % 8;                                      // Ours with one bit changed
            if (what == 11) fill(flash, 1 + rand() % sizeof flash);                                      // Random bytes of any length
            if (what == 12) { int n = seed ? rand() % SAVE_LOG : SAVE_COPY; memset(flash + n, 0xFF, SAVE_SIZE - n); }     // Ours, cut off
            if (what == 13) memset(flash + SAVE_LOG + rand() % (SAVE_PAGE * 6), 0xFF, SAVE_PAGE * 6);    // The end of the log is missing
            memcpy(before, flash, sizeof flash); at = what; part = seed; changes = 0; save_open(&s, &chip, game, size, clock);
            bool plain = what == 8 || (what == 11 && s.kind == SAVE_PLAIN) || (what == 12 && s.kind == SAVE_PLAIN);
            if (what >= 12 && s.kind == SAVE_FOUND) { CHECK(!memcmp(s.data, new, all)); continue; }      // Both copies or the first entries are still there
            CHECK(s.kind == (plain ? SAVE_PLAIN : SAVE_UNKNOWN)); CHECK(!plain || !memcmp(s.data, flash, all)); fill(new, all); store(new); CHECK(!changes && !memcmp(before, flash, sizeof flash));
        }
    }
    for (int size = 0; size <= 0x20000; size += 0x10000) { memset(flash, 0xFF, sizeof flash); changes = 0; CHECK(save_open(&s, &chip, 7, size, size)  == SAVE_UNKNOWN); CHECK(!save_begin(&s) && !changes); }
    printf("SAVE %ld checks, %ld bad\n", checks, bad); return bad != 0;
}
