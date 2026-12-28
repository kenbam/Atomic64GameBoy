#pragma once
#include <stdint.h>
// Seconds since 1970 from the clock on the controller bus, which the cartridge answers for. 0: there is none, or it isn't set.
uint32_t clock_today(void);
