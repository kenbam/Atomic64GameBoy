// Keeps the save in FlashRAM. Content that we don't recognize is never erased or written.
#include "save.h"
#include <string.h>

// IN_MAIN: the first place is good. IN_COPY: the copy is, the first place is being written.
enum { IN_MAIN = 1, IN_COPY = 2, LOG_PAGES = (SAVE_SIZE - SAVE_LOG) / SAVE_PAGE, SUMMED = 0x800 };
typedef struct { char name[8]; uint32_t number, state, game, size, sum, check; } entry_t;      // Big end first, like the console
static uint32_t big(uint32_t v) { const union { uint8_t b[4]; uint32_t v; } one = { { 0, 0, 0, 1 } }; return one.v == 1 ? v : __builtin_bswap32(v); }
static void swap(entry_t *e) { for (uint32_t *v = &e->number; v <= &e->check; v++) *v = big(*v); }
static const char name[8] = "GB save";

static uint32_t sum_on(uint32_t sum, const void *data, uint32_t bytes) {      // CRC-32, 0 to start
    static uint32_t table[256]; const uint8_t *d = data; sum = ~sum;
    if (!table[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t v = i; for (int k = 0; k < 8; k++) v = v >> 1 ^ (v & 1 ? 0xEDB88320 : 0); table[i] = v; }
    while (bytes--) sum = sum >> 8 ^ table[(sum ^ *d++) & 255];
    return ~sum;
}
static uint32_t sum_of(const void *data, uint32_t bytes) { return sum_on(0, data, bytes); }
static bool blank(const save_t *s, uint32_t from, uint32_t to) {     // All 00 or all FF, for each sector, because we erase them one by one
    uint8_t b[SAVE_PAGE], first = 0;
    for (uint32_t at = from; at < to;) {
        uint32_t n = to - at < sizeof b ? to - at : sizeof b; s->chip->read(at, b, n);
        if (at == from || at % SAVE_SECTOR == 0) { first = b[0]; if (first && first != 0xFF) return false; }
        for (uint32_t i = 0; i < n; i++) if (b[i] != first) return false;
        at += n;
    }
    return true;
}
static bool load(save_t *s, uint32_t at, uint32_t *sum) { s->chip->read(at, s->data, s->size); *sum = sum_of(s->data, s->size); return true; }
static bool copy_is_same(const save_t *s) {
    uint8_t a[SAVE_PAGE], b[SAVE_PAGE];
    for (uint32_t at = 0; at < s->size; at += SAVE_PAGE) {
        uint32_t n = s->size - at < SAVE_PAGE ? s->size - at : SAVE_PAGE; s->chip->read(at, a, n); s->chip->read(SAVE_COPY + at, b, n);
        if (memcmp(a, b, n)) return false;
    }
    return true;
}

// The last good entry. false: something in the log is not ours
static bool read_log(save_t *s, entry_t *last) {
    memset(last, 0, sizeof *last); s->next_page = 0; uint8_t page[SAVE_PAGE];
    for (int i = 0; i < LOG_PAGES; i++) {
        s->chip->read(SAVE_LOG + i * SAVE_PAGE, page, sizeof page);
        int used = 0, zero = 0; for (int k = 0; k < SAVE_PAGE; k++) used += page[k] != 0xFF, zero += !page[k];
        if (!used) continue;
        if (zero == SAVE_PAGE) { s->next_page = LOG_PAGES; continue; }     // Never erased yet
        s->next_page = i + 1; entry_t e; memcpy(&e, page, sizeof e);
        if (!memcmp(e.name, name, 8) && e.check == big(sum_of(&e, sizeof e - 4))) { swap(&e); if (e.number > last->number) *last = e; continue; }
        // Half an entry of ours is fine, that is the power going off
        for (int k = 0; k < 8; k++) if (page[k] != (uint8_t)name[k] && (k == 0 || page[k] != 0xFF)) return false;
    }
    return true;
}

// Only two kinds of content are ever written: an empty one, and one that is surely ours. Ours has an entry in the log for this game with
// the sum of what is there, or, while the log is renewed, two copies that are the same.
static save_kind_t look(save_t *s) {
    uint32_t sum, end = (s->size + SAVE_PAGE - 1) & -SAVE_PAGE; entry_t e;
    bool log_empty = blank(s, SAVE_LOG, SAVE_SIZE), main_new = blank(s, 0, end), copy_new = blank(s, SAVE_COPY, SAVE_COPY + end);
    if (!log_empty && !read_log(s, &e)) return SAVE_UNKNOWN;
    if (log_empty || !e.number) {       // Empty, not ours, or the power went off in our first entry or while the log was erased
        if (!blank(s, end, SAVE_COPY) || !blank(s, SAVE_COPY + end, SAVE_LOG)) return SAVE_UNKNOWN;
        if (main_new && copy_new) return SAVE_NEW;
        load(s, 0, &s->sum); if (!memcmp(s->data, "GB64", 4)) return SAVE_UNKNOWN;      // gb64: settings, then one compressed block
        if (!main_new && copy_is_same(s)) return SAVE_FOUND;
        // Like the file of a PC emulator, but the start of any other format can look the same
        return log_empty && copy_new ? SAVE_PLAIN : SAVE_UNKNOWN;
    }
    s->number = e.number;
    if (e.game != s->game || e.size != s->size) return SAVE_UNKNOWN;
    s->in_copy = e.state == IN_COPY;
    if (s->in_copy && !copy_is_same(s)) { load(s, SAVE_COPY, &sum); s->sum = sum; s->main_broken = true; return sum == e.sum ? SAVE_FOUND : SAVE_UNKNOWN; }
    if (main_new && !e.sum) return SAVE_NEW;       // Only the first entry was written
    load(s, 0, &s->sum); return s->sum == e.sum ? SAVE_FOUND : SAVE_UNKNOWN;
}
save_kind_t save_open(save_t *s, const save_chip_t *chip, uint32_t game, uint32_t ram_size, bool clock) {
    memset(s, 0, sizeof *s); s->chip = chip; s->game = game; s->size = ram_size + (clock ? SAVE_CLOCK : 0);
    s->kind = ram_size > SAVE_MOST || !s->size ? SAVE_UNKNOWN : look(s); s->there = s->kind == SAVE_FOUND ? s->sum : 0;
    return s->kind;
}

static void put(save_t *s, int page, const void *data) {
    memcpy(s->sent_data, data, SAVE_PAGE); s->chip->write(page, s->sent_data); s->sent = true; s->sent_page = page;
}
static void look_at_sent(save_t *s) {
    uint8_t b[SAVE_PAGE] __attribute__((aligned(16))); s->chip->read(s->sent_page * SAVE_PAGE, b, sizeof b);
    if (memcmp(b, s->sent_data, sizeof b)) s->failed = true;
    s->sent = false;
}
static void note(save_t *s, int state, uint32_t sum) {
    uint8_t page[SAVE_PAGE] __attribute__((aligned(16))); memset(page, 0, sizeof page);
    entry_t e = { .number = ++s->number, .state = state, .game = s->game, .size = s->size, .sum = sum }; memcpy(e.name, name, 8);
    swap(&e); e.check = big(sum_of(&e, sizeof e - 4)); memcpy(page, &e, sizeof e); put(s, SAVE_LOG / SAVE_PAGE + s->next_page++, page);
}
// 0 nothing to do, then the parts in their order. LOG_*: the log is full, or not there yet.
enum { REST, SUM, FIX_ERASE, FIX, FIX_NOTE, LOG_COPY_ERASE, LOG_COPY, LOG_ERASE, LOG_FIRST, COPY_ERASE, COPY, COPY_NOTE, MAIN_ERASE, MAIN, MAIN_NOTE, END };
static int after_fix(const save_t *s) { return !s->number ? LOG_ERASE : s->next_page + 2 <= LOG_PAGES ? COPY_ERASE : LOG_COPY_ERASE; }
bool save_begin(save_t *s) {
    if (s->kind == SAVE_UNKNOWN || s->kind == SAVE_PLAIN || s->failed || s->step) return false;
    s->page = 0; s->sum = 0; s->step = SUM;
    return true;
}
static bool erase(save_t *s, uint32_t from) {       // One sector at a time. true: all done
    int sectors = (s->size + SAVE_SECTOR - 1) / SAVE_SECTOR; s->chip->erase(from / SAVE_SECTOR + s->page++);
    if (s->page < sectors) return false;
    s->page = 0; return true;
}
static bool copy(save_t *s, uint32_t from, uint32_t to) {      // One page. true: all done
    int pages = (s->size + SAVE_PAGE - 1) / SAVE_PAGE;
    uint8_t b[SAVE_PAGE] __attribute__((aligned(16))); s->chip->read(from + s->page * SAVE_PAGE, b, sizeof b); put(s, to / SAVE_PAGE + s->page, b);
    if (++s->page < pages) return false;
    s->page = 0; return true;
}
bool save_step(save_t *s) {
    int pages = (s->size + SAVE_PAGE - 1) / SAVE_PAGE;
    if (s->step && s->chip->busy()) return true;
    if (s->sent) look_at_sent(s);
    if (s->failed) s->step = REST;
    switch (s->step) {
    case REST: return false;
    case SUM: {
        uint32_t left = s->size - s->page * SAVE_PAGE, n = left < SUMMED ? left : SUMMED;
        s->sum = sum_on(s->sum, s->data + s->page * SAVE_PAGE, n); s->page += SUMMED / SAVE_PAGE; if (n < left) break;
        s->page = 0; s->step = s->main_broken ? FIX_ERASE : s->in_copy ? FIX_NOTE : after_fix(s); break;
    }
    // The power went off while the first place was written, so only the copy is good
    case FIX_ERASE: if (erase(s, 0)) s->step++; break;
    case FIX: if (copy(s, SAVE_COPY, 0)) { s->main_broken = false; s->step++; } break;
    case FIX_NOTE:      // Both are the same now. Without room for the entry the log can go at once
        s->in_copy = false; s->step = LOG_ERASE;
        if (s->next_page < LOG_PAGES) { note(s, IN_MAIN, s->there); s->step = after_fix(s); }
        break;
    // Without a log the copy has to be the same as the first place, or nobody could tell which one is good
    case LOG_COPY_ERASE: if (erase(s, SAVE_COPY)) s->step++; break;
    case LOG_COPY: if (copy(s, 0, SAVE_COPY)) s->step++; break;
    case LOG_ERASE: s->chip->erase(SAVE_LOG / SAVE_SECTOR); s->next_page = 0; s->step++; break;
    case LOG_FIRST: note(s, IN_MAIN, s->there); s->step++; break;
    case COPY_ERASE: if (erase(s, SAVE_COPY)) s->step++; break;
    case COPY: case MAIN:
        put(s, (s->step == COPY ? SAVE_COPY / SAVE_PAGE : 0) + s->page, s->data + s->page * SAVE_PAGE);
        if (++s->page == pages) { s->page = 0; s->step++; }
        break;
    case COPY_NOTE: note(s, IN_COPY, s->sum); s->step++; break;
    case MAIN_ERASE: if (erase(s, 0)) s->step++; break;
    case MAIN_NOTE: note(s, IN_MAIN, s->sum); s->there = s->sum; s->step++; break;
    case END: s->step = REST; s->kind = SAVE_FOUND; return false;
    }
    return true;
}
