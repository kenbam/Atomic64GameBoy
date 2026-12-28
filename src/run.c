#include "run.h"
#include "battery.h"
#include "speaker.h"
#include <libdragon.h>
#include <string.h>

enum { IDLE = 50 };      // Samples, 1.5 ms
run_t gRun; static int left;
void run_start(screen_t mode) {
    picture_init(); speaker_open(SOUND_RATE); screen_open(mode); left = 144 * GB_LINE - GB_FRAME; gPictureLate = true;
    memset(speaker_room(), 0, AHEAD * 4); speaker_play(PIECE);
}
void run_frame(cpu_t *cpu, mem_t *mem, uint8_t pad, int extra_ms) {
    uint32_t begin = TICKS_READ(); while (speaker_left() > AHEAD) if (speaker_left() > AHEAD + IDLE) battery_idle();
    gRun.left = speaker_left(); gPictureSkip = gRun.left < LOW; uint32_t start = TICKS_READ();
    gb_pad(cpu, mem, pad); for (left += GB_FRAME; left > 0; cpu_wrap(cpu)) left -= cpu_run(cpu, mem, left, 0);       // Returns early when the LCD goes off
    if (extra_ms) wait_ms(extra_ms);
    uint32_t ran = TICKS_READ(); battery_frame(mem, cpu->unscaled);
    uint32_t saved = TICKS_READ(); gRun.sound = speaker_room(); gRun.samples = sound_mix(&gSound, cpu->unscaled * 2, gRun.sound);
    uint32_t mixed = TICKS_READ(); speaker_play(gRun.samples); screen_show();
    uint32_t end = TICKS_READ(); gRun.rdp = screen_rdp_ticks();
    gRun.waited = start - begin; gRun.game = ran - start; gRun.saving = saved - ran; gRun.mixing = mixed - saved; gRun.showing = end - mixed; gRun.all = end - start;
}
