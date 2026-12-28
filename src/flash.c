// The FlashRAM of the cartridge as a save_chip_t. libdragon's functions wait until a sector is erased, which takes 200 ms
// on the console, or a page is written. Here both are only started, and save.c asks whether they are over.
#include "flash.h"
#include <libdragon.h>
#include <string.h>

// From libdragon's flashram_internal.h, which is not installed
void flashram_clear_status(void);

enum { COMMAND = 0x08010000, STATUS = 0x08000000, ERASE_AT = 0x4B000000, ERASE_NOW = 0x78000000, LOAD = 0xB4000000, PROGRAM = 0xA5000000, WRITING = 1, ERASING = 2 };
static int working;
static void read(uint32_t at, void *to, uint32_t bytes) { flashram_read(to, at, bytes); }
static void erase(int sector) { io_write(COMMAND, ERASE_AT | sector * (SAVE_SECTOR / SAVE_PAGE)); io_write(COMMAND, ERASE_NOW); working = ERASING; }
static bool busy(void) {
    if (!working) return false;
    if (io_read(STATUS) & working) return true;
    flashram_clear_status(); working = 0; return false;
}
static void write(int page, const void *from) {
    static uint8_t b[SAVE_PAGE] __attribute__((aligned(16))); memcpy(b, from, sizeof b); data_cache_hit_writeback(b, sizeof b);
    io_write(COMMAND, LOAD); dma_write_raw_async(b, STATUS, sizeof b); dma_wait(); io_write(COMMAND, PROGRAM | page); working = WRITING;
}
const save_chip_t *flash_chip(void) {
    static const save_chip_t chip = { .read = read, .erase = erase, .busy = busy, .write = write };
    return flashram_init(NULL, NULL) ? &chip : NULL;
}
