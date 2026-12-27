// Saves on a PC: what we write comes back, and a file that we don't recognize stays as it is.
#include "../src/save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[0x8000], back[0x8000], now[5] = { 1, 2, 3, 4, 1 }, latched[5] = { 5, 6, 7, 8, 0x81 }, n2[5], l2[5], buffer[0x20000], again[0x20000]; static int bad, checks;
#define CHECK(x) (checks++, (x) ? 0 : (bad++, printf("line %d: %s\n", __LINE__, #x)))
static void put(const char *path, const void *b, size_t n) { FILE *f = fopen(path, "wb"); fwrite(b, 1, n, f); fclose(f); }
static long get(const char *path) { FILE *f = fopen(path, "rb"); if (!f) return -1; long n = fread(again, 1, sizeof again, f); fclose(f); return n; }
static void clean(void) { remove("t.sav"); remove("t.sav.new"); }

int main(void) {
    uint64_t when; srand(1); for (int i = 0; i < sizeof ram; i++) ram[i] = rand();
    save_t plain = { ram, 0x2000 }, watch = { ram, 0x8000, now, latched };
    // Comes back
    clean(); CHECK(save_kind("t.sav", &plain) == SAVE_NONE && save_store("t.sav", &plain, 0) && get("t.sav") == 0x2000 && !memcmp(again, ram, 0x2000));
    CHECK(save_store("t.sav", &plain, 0) && get("t.sav.new") < 0);
    save_t to = { back, 0x2000 }; CHECK(save_load("t.sav", &to, &when) == SAVE_KNOWN && !memcmp(back, ram, 0x2000));
    clean(); CHECK(save_store("t.sav", &watch, 0x123456789AULL) && get("t.sav") == 0x8000 + 48);
    save_t to2 = { back, 0x8000, n2, l2 };
    CHECK(save_load("t.sav", &to2, &when) == SAVE_KNOWN && when == 0x123456789AULL && !memcmp(now, n2, 5) && !memcmp(latched, l2, 5) && !memcmp(back, ram, 0x8000));
    memcpy(buffer, again, 0x8000 + 48); put("t.sav", buffer, 0x8000 + 44); CHECK(save_load("t.sav", &to2, &when) == SAVE_KNOWN && when == 0x3456789A && save_store("t.sav", &watch, 1));
    put("t.sav", buffer, 0x8000); CHECK(save_load("t.sav", &to2, &when) == SAVE_KNOWN && when == 0);        // The game was played without a clock before
    // Not ours: nothing may change, neither the file nor the memory of the game
    static const long sizes[] = { 0, 1, 3, 4, 512, 0x1FFF, 0x2000, 0x2001, 0x2000 + 44, 0x2000 + 48, 0x4000, 0x7FFF, 0x8000, 0x8000 + 43, 0x8000 + 44, 0x8000 + 48, 0x8000 + 49, 0x10000, 0x1C000 };
    for (int gb64 = 0; gb64 < 2; gb64++) for (int i = 0; i < sizeof sizes / sizeof *sizes; i++) for (int w = 0; w < 2; w++) for (int side = 0; side < 2; side++) {
        save_t s = w ? watch : plain; long more = sizes[i] - s.ram_size; if (!gb64 && (more == 0 || (w && (more == 44 || more == 48)))) continue;
        for (int k = 0; k < sizes[i]; k++) buffer[k] = rand();
        if (gb64) memcpy(buffer, "SVID", 4);
        const char *at = side ? "t.sav.new" : "t.sav"; clean(); put(at, buffer, sizes[i]);
        save_t t = { back, s.ram_size, w ? n2 : NULL, w ? l2 : NULL }; memset(back, 0x5A, sizeof back); memset(n2, 0x5A, 5);
        CHECK(save_load("t.sav", &t, &when) == SAVE_UNKNOWN); CHECK(back[0] == 0x5A && back[s.ram_size - 1] == 0x5A && n2[0] == 0x5A);
        CHECK(!save_store("t.sav", &s, 7)); CHECK(get(at) == sizes[i] && !memcmp(again, buffer, sizes[i])); CHECK(get(side ? "t.sav" : "t.sav.new") < 0);
    }
    // The power goes off: half a new file next to a whole old one, and a whole new one without the old one
    clean(); put("t.sav", ram, 0x2000); put("t.sav.new", ram, 100); CHECK(save_load("t.sav", &to, &when) == SAVE_KNOWN && save_store("t.sav", &plain, 0) && get("t.sav") == 0x2000 && get("t.sav.new") < 0);
    clean(); put("t.sav.new", ram, 0x2000); memset(back, 0, sizeof back); CHECK(save_load("t.sav", &to, &when) == SAVE_KNOWN && !memcmp(back, ram, 0x2000) && save_store("t.sav", &plain, 0) && get("t.sav") == 0x2000);
    // Not readable, here a folder with that name
    clean(); CHECK(save_kind(".", &plain) == SAVE_UNKNOWN && !save_store(".", &plain, 0));
    clean(); printf("SAVE %d checks, %d bad\n", checks, bad); return bad != 0;
}
