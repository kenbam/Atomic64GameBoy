#pragma once
#include <stdbool.h>
#include <stdint.h>

// The save lies in 128 KB of FlashRAM. First the cartridge memory as it is, behind it 48 bytes for a clock, like the
// .sav files of other emulators. A copy starts at 64 KB, a log at 112 KB. It says which of the two is good, so one of
// them survives when the power goes off. Cartridges with more than 32 KB have no room for that and can't save yet.
enum { SAVE_PAGE = 128, SAVE_SECTOR = 0x4000, SAVE_SIZE = 0x20000, SAVE_COPY = 0x10000, SAVE_LOG = 0x1C000, SAVE_MOST = 0x8000, SAVE_CLOCK = 48 };
typedef struct {
    void (*read)(uint32_t at, void *to, uint32_t bytes);
    void (*erase)(int sector);                      // Only starts it. It can take 200 ms
    bool (*busy)(void);                             // Asked at the start of each step. true: nothing else may happen yet
    void (*write)(int page, const void *from);      // 128 bytes, into an erased page. Only starts it
} save_chip_t;

// SAVE_UNKNOWN: something is there that we don't recognize, or the cartridge has too much memory.
// SAVE_PLAIN: has no mark of ours, but looks like the file of a PC emulator. data has it. Nothing is written in either case.
typedef enum { SAVE_NEW, SAVE_FOUND, SAVE_UNKNOWN, SAVE_PLAIN } save_kind_t;
typedef struct {
    const save_chip_t *chip; save_kind_t kind;
    uint32_t game, size;                // size: memory and clock
    uint32_t next_page, number, sum, there;     // The log. there: the sum of the save that is there now
    int step, page, sent_page; bool sent, failed, in_copy, main_broken;
    uint8_t data[SAVE_MOST + SAVE_PAGE] __attribute__((aligned(16))), sent_data[SAVE_PAGE] __attribute__((aligned(16)));
} save_t;

// data has the save after SAVE_FOUND. game: a number that is the same for the same game.
save_kind_t save_open(save_t *s, const save_chip_t *chip, uint32_t game, uint32_t ram_size, bool clock);
bool save_begin(save_t *s);             // Starts to write data, which must not change until save_step returns false
bool save_step(save_t *s);              // Never waits: it starts to erase a sector or to write a page, or finds the last one unfinished. true: call it again
