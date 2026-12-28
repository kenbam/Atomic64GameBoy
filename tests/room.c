// The sound of a program that never collects it: no write past the room, and the same NR52 as with a mix per frame.
#include "../src/sound.h"
#include <stdio.h>
#include <stdlib.h>
int main(void) {
    static sound_t a, b; static int16_t out[2048 + 8]; int bad = 0; long writes = 0;
    for (int color = 0; color < 2; color++) for (int seed = 0; seed < 20; seed++) {
        srand(seed); uint32_t t = 0xFFFF0000u, frame = t; sound_start(&a, t, color); sound_start(&b, t, color);
        sound_write(&a, t, 0xFF26, 0x80); sound_write(&b, t, 0xFF26, 0x80);
        for (int i = 0; i < 20000; i++, writes++) {
            t += rand() % 100 ? rand() % 2000 : rand() % 300000;        // Also longer than the room
            while ((int32_t)(t - frame) > 35112) { frame += 35112; sound_mix(&a, frame, out); }
            int addr = 0xFF10 + rand() % 0x30, value = rand() & 255; if (addr == 0xFF26 && rand() % 20) value |= 0x80;
            if (rand() % 50 == 0) sound_div(&a, t), sound_div(&b, t); else sound_write(&a, t, addr, value), sound_write(&b, t, addr, value);
            bad += a.regs[0x16] != b.regs[0x16];
        }
    }
    printf("ROOM %ld writes, %d different\n", writes, bad); return bad != 0;
}
