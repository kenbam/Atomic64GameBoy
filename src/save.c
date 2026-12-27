// Reads and writes saves. A file that we don't recognize is never written, renamed or removed.
#include "save.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

enum { CLOCK = 48, SHORT_CLOCK = 44 };      // Ten numbers and the time of the save. The short one has only 32 bits for the time

static save_kind_t kind(FILE *f, const save_t *s) {
    uint8_t first[4] = { 0 };
    if (fread(first, 1, 4, f) != 4 || !memcmp(first, "SVID", 4)) return SAVE_UNKNOWN;       // gb64 starts its files like this
    if (fseek(f, 0, SEEK_END)) return SAVE_UNKNOWN;
    long size = ftell(f), more = size - (long)s->ram_size;
    return more == 0 || (s->now && (more == CLOCK || more == SHORT_CLOCK)) ? SAVE_KNOWN : SAVE_UNKNOWN;
}
save_kind_t save_kind(const char *path, const save_t *s) {
    errno = 0; FILE *f = fopen(path, "rb");
    if (!f) return errno == ENOENT ? SAVE_NONE : SAVE_UNKNOWN;
    save_kind_t k = kind(f, s); fclose(f); return k;
}

// The new file is written next to the old one, so there is a whole one at any time
static bool other(char *to, size_t size, const char *path) { return snprintf(to, size, "%s.new", path) < (int)size; }

save_kind_t save_load(const char *path, save_t *s, uint64_t *when) {
    char next[512]; *when = 0; save_kind_t k = save_kind(path, s);
    if (k == SAVE_NONE && other(next, sizeof next, path)) k = save_kind(path = next, s);    // The power went off just before the new file got its name
    if (k != SAVE_KNOWN) return k;
    FILE *f = fopen(path, "rb"); if (!f) return SAVE_UNKNOWN;
    uint8_t c[CLOCK] = { 0 };
    bool good = fseek(f, 0, SEEK_END) == 0 && ftell(f) >= (long)s->ram_size; long size = ftell(f); rewind(f);
    good = good && fread(s->ram, 1, s->ram_size, f) == s->ram_size;
    if (good && size > (long)s->ram_size && fread(c, 1, size - s->ram_size, f) == size - s->ram_size) {
        for (int i = 0; i < 5; i++) s->now[i] = c[i * 4], s->latched[i] = c[20 + i * 4];
        for (int i = 7; i >= 0; i--) *when = *when << 8 | c[40 + i];
    }
    fclose(f); return good ? SAVE_KNOWN : SAVE_UNKNOWN;
}

bool save_store(const char *path, const save_t *s, uint64_t when) {
    char next[512]; if (!other(next, sizeof next, path)) return false;
    save_kind_t old = save_kind(path, s), left = save_kind(next, s);
    if (old == SAVE_UNKNOWN) return false;
    if (left == SAVE_UNKNOWN && old == SAVE_NONE) return false;     // Not ours, or the only thing that is left
    FILE *f = fopen(next, "wb"); if (!f) return false;
    uint8_t c[CLOCK] = { 0 };
    if (s->now) { for (int i = 0; i < 5; i++) c[i * 4] = s->now[i], c[20 + i * 4] = s->latched[i]; for (int i = 0; i < 8; i++) c[40 + i] = when >> i * 8; }
    bool good = fwrite(s->ram, 1, s->ram_size, f) == s->ram_size && (!s->now || fwrite(c, 1, CLOCK, f) == CLOCK);
    good = !fclose(f) && good && save_kind(next, s) == SAVE_KNOWN;
    if (!good) return false;
    if (old == SAVE_KNOWN && remove(path)) return false;
    return !rename(next, path);
}
