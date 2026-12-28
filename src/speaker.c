#include "speaker.h"
#include <libdragon.h>

typedef volatile struct { uint32_t address, length, control, status, rate, bits; } ai_t;
#define AI ((ai_t *)0xA4500000)
enum { PIECES = 8, FULL = 1u << 31, BUSY = 1 << 30 };
static int16_t (*pieces)[PIECE * 2 + 32];       // Never ends on a multiple of 8 KB, which the hardware can't take
static int length[PIECES]; static volatile uint32_t put, taken; static bool started;
uint32_t gSpeakerDry;

static void feed(void) {
    while (taken != put && !(AI->status & FULL)) {
        int i = taken % PIECES;
        AI->address = PhysicalAddr(pieces[i]); AI->length = length[i] * 4; taken++;
    }
}
void speaker_open(int rate) {
    pieces = malloc_uncached_aligned(64, PIECES * sizeof pieces[0]);
    int clock = get_tv_type() == TV_PAL ? 49656530 : get_tv_type() == TV_MPAL ? 48628316 : 48681818;
    // The hardware plays an odd divider like the next even one
    int divide = (clock / rate + 1) / 2 * 2, bits = divide / 66; if (bits > 16) bits = 16;
    AI->rate = divide - 1; AI->bits = bits - 1; AI->control = 1;
    register_AI_handler(feed); set_AI_interrupt(1);
}
int16_t *speaker_room(void) { return pieces[put % PIECES]; }
void speaker_play(int samples) {
    if (!samples || put - taken >= PIECES - 2) return;
    disable_interrupts();
    if (started && taken == put && !(AI->status & BUSY)) gSpeakerDry++;
    length[put % PIECES] = samples; put++; started = true; feed();
    enable_interrupts();
}
int speaker_left(void) {
    disable_interrupts();
    int left = (AI->status & BUSY ? AI->length / 4 : 0);
    if (AI->status & FULL) left += length[(taken - 1) % PIECES];
    for (uint32_t i = taken; i != put; i++) left += length[i % PIECES];
    enable_interrupts();
    return left;
}
