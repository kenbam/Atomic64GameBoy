// Makes save files for the console and says what is in one, with src/save.c: saved show FILE ROM | saved make KIND FILE ROM
#include "../src/save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t flash[SAVE_SIZE], rom[0x8000]; static save_t s;
static void rd(uint32_t at, void *to, uint32_t n) { memcpy(to, flash + at, n); }
static void er(int sector) { memset(flash + sector * SAVE_SECTOR, 0xFF, SAVE_SECTOR); }
static void wr(int page, const void *from) { const uint8_t *f = from; for (int i = 0; i < SAVE_PAGE; i++) flash[page * SAVE_PAGE + i] &= f[i]; }
static bool no(void) { return false; }
static const save_chip_t chip = { rd, er, no, wr };
static void open_it(void) { uint32_t game = 0; for (int i = 0x134; i < 0x150; i++) game = game * 31 + rom[i]; save_open(&s, &chip, game, 0x8000, rom[0x147] == 0x10); }
static void content(int counter) {      // As tests/keep.py leaves it
    for (int b = 0; b < 4; b++) for (int i = 0; i < 0x2000; i++) s.data[b * 0x2000 + i] = (i & 255) * 5 + (0xA0 + (i >> 8)) + b * 16;
    s.data[0] = 0x4B; s.data[1] = 0x50; s.data[2] = counter;
    for (int k = counter > 4 ? counter - 3 : 1; k <= counter; k++) for (int i = 0; i < 256; i++) s.data[(k & 3) * 0x2000 + 0x1000 + i] = i ^ k;
    if (rom[0x147] == 0x10) { memset(s.data + 0x8000, 0, SAVE_CLOCK); static const uint8_t t[5] = { 58, 59, 23, 255, 1 }; for (int i = 0; i < 5; i++) s.data[0x8000 + i * 4] = t[i]; }
}
static void show(void) {
    uint32_t sum = 0; for (int i = 0; i < SAVE_SIZE; i += 4) sum = sum * 31 + ((uint32_t)flash[i] << 24 | flash[i + 1] << 16 | flash[i + 2] << 8 | flash[i + 3]);
    open_it(); uint8_t got[SAVE_MOST]; memcpy(got, s.data, sizeof got); int n = got[2]; uint8_t *c = s.data + 0x8000;
    printf("kind %d number %u next %u all %08x content %08x counter %d clock %d:%02d:%02d day %d flags %02x", s.kind, s.number, s.next_page, sum, s.sum, n, c[8], c[4], c[0], c[12], c[16]);
    content(n); printf(" memory %s\n", s.kind == SAVE_FOUND || s.kind == SAVE_PLAIN ? memcmp(got, s.data, sizeof got) ? "DIFFERENT" : "right" : "-");
}
int main(int argc, char **argv) {
    bool make = !strcmp(argv[1], "make"); const char *kind = argv[2], *file = argv[make ? 3 : 2];
    FILE *f = fopen(argv[make ? 4 : 3], "rb"); fread(rom, 1, sizeof rom, f); fclose(f);
    if (!make) { f = fopen(file, "rb"); if (!f || fread(flash, 1, sizeof flash, f) != sizeof flash) { puts("no file"); return 1; } fclose(f); show(); return 0; }
    memset(flash, 0xFF, sizeof flash); open_it();
    if (strcmp(kind, "empty")) {
        for (int k = 99; k <= 100; k++) { content(k); save_begin(&s); while (save_step(&s)) if (k == 100 && !strcmp(kind, "cut") && !s.main_broken && s.next_page == 4 && s.page > 100) break; }
        if (!strcmp(kind, "copy")) for (int i = 0; i < 5000; i++) flash[SAVE_COPY + 7000 + i] ^= i * 37 + 1;
        if (!strcmp(kind, "foreign")) { memset(flash, 0xFF, sizeof flash); srand(5); memcpy(flash, "GB64\0\0\0\2", 8); for (int i = 8; i < 20000; i++) flash[i] = rand(); }
    }
    f = fopen(file, "wb"); fwrite(flash, 1, sizeof flash, f); fclose(f); show();
}
