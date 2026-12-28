#pragma once
#include "gb.h"
#include "save.h"

// Keeps the memory and clock of a cartridge with a battery.
// BATTERY_FOREIGN: the save memory has something we don't recognize. BATTERY_PLAIN: it may be the file of a PC emulator,
// and the game has it. BATTERY_BIG: more memory than there is room for. In these three and without a chip nothing is written, and the player has to say so before the game starts.
typedef enum { BATTERY_NONE, BATTERY_KEPT, BATTERY_FOREIGN, BATTERY_PLAIN, BATTERY_BIG, BATTERY_NO_CHIP } battery_t;
extern save_t gSave;
extern uint32_t gSavesWritten;
// After gb_start. today: seconds since 1970, or 0 when nobody knows. The clock goes on by the time that has passed.
battery_t battery_start(mem_t *m, const uint8_t *rom, const save_chip_t *chip, uint64_t today);
void battery_frame(mem_t *m, uint32_t now);     // Once per frame, now is cpu.unscaled. Writes when the game has finished to
void battery_idle(void);                        // Goes on with writing, at most 1 ms. For the time that is left in a frame
