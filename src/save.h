#pragma once
#include <stdbool.h>
#include <stdint.h>

// A save is the cartridge memory as it is, and for a clock 48 bytes behind it that other emulators use too.
typedef struct { uint8_t *ram; uint32_t ram_size; uint8_t *now, *latched; } save_t;      // now is NULL without a clock
typedef enum { SAVE_NONE, SAVE_KNOWN, SAVE_UNKNOWN } save_kind_t;

// SAVE_UNKNOWN is any file that is not exactly what we would write: another size, empty, not readable, or from gb64.
save_kind_t save_kind(const char *path, const save_t *s);
save_kind_t save_load(const char *path, save_t *s, uint64_t *when);     // Changes s only for SAVE_KNOWN
bool save_store(const char *path, const save_t *s, uint64_t when);      // false: nothing was written, or the old file is still there
