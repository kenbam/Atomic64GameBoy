// Only reads the clock. libdragon's rtc_init also looks for the kind of cartridge with that cartridge's own commands,
// and turns on writing to the game on an SC64.
#include "clock.h"
#include <libdragon.h>
#include <time.h>

enum { PORT = 4, IDENTIFY = 6, READ = 7, TIME = 2 };
static int number(uint8_t bcd) { return (bcd >> 4) * 10 + (bcd & 15); }
uint32_t clock_today(void) {
    uint8_t kind[3] = { 0 }, t[9] = { 0 };
    joybus_exec_cmd(PORT, 1, sizeof kind, (uint8_t[]){ IDENTIFY }, kind); if (kind[0] || kind[1] != 0x10) return 0;
    joybus_exec_cmd(PORT, 2, sizeof t, (uint8_t[]){ READ, TIME }, t);
    struct tm d = { .tm_sec = number(t[0]), .tm_min = number(t[1]), .tm_hour = number(t[2] & 0x7F), .tm_mday = number(t[3]), .tm_mon = number(t[5]) - 1, .tm_year = number(t[6]) + number(t[7]) * 100 };
    if (d.tm_mon < 0 || d.tm_mon > 11 || d.tm_mday < 1 || d.tm_mday > 31 || d.tm_hour > 23 || d.tm_min > 59 || d.tm_sec > 59 || d.tm_year < 124) return 0;
    return mktime(&d);
}
