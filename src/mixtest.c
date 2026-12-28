// The last step of the sound on the CPU and on the RSP: ticks for a frame of 548 samples, and whether both give the same.
#include "console.h"
#include "sound.h"
#include <string.h>
DEFINE_RSP_UCODE(rsp_mix);
enum { N = 548 };
static sound_t s; static int32_t steps[N + 4][2] __attribute__((aligned(16)));
int main(void) {
    uint32_t *r = console_begin(); rspq_init(); uint32_t overlay = rspq_overlay_register(&rsp_mix);
    int16_t *ours = malloc_uncached_aligned(16, N * 4), *theirs = malloc_uncached_aligned(16, N * 4); int32_t *state = malloc_uncached_aligned(16, 16);
    memset(state, 0, 16); sound_start(&s, 0, false); uint32_t cpu = 0, given = 0, rsp = 0, wrong = 0, seed = 1;
    for (int f = 0; f < 200; f++) {
        memset(s.steps, 0, sizeof s.steps);
        for (int i = 0; i < N; i += 5) for (int k = 0; k < 2; k++) { seed = seed * 1103515245 + 12345; s.steps[i][k] = (int)(seed >> 16 & 0x7FFF) - 0x4000 - s.sum[k] / 8; }
        memcpy(steps, s.steps, sizeof steps); data_cache_hit_writeback_invalidate(steps, sizeof steps); data_cache_hit_writeback_invalidate(s.steps, sizeof steps);
        disable_interrupts(); uint32_t t = TICKS_READ(); sound_mix(&s, s.start + N * 64, ours); cpu += TICKS_READ() - t;
        // What the CPU has to do for the RSP: bring the steps to memory, clear them for the next frame, queue the command
        memcpy(s.steps, steps, sizeof steps);
        t = TICKS_READ(); data_cache_hit_writeback_invalidate(s.steps, N * 8); rspq_write(overlay, 0, N, PhysicalAddr(steps), PhysicalAddr(theirs), PhysicalAddr(state)); rspq_flush();
        memset(s.steps, 0, N * 8); given += TICKS_READ() - t; enable_interrupts();
        rspq_wait(); t = TICKS_READ(); rspq_write(overlay, 0, N, PhysicalAddr(steps), PhysicalAddr(theirs), PhysicalAddr(state)); 
        rspq_flush(); rspq_wait(); rsp += TICKS_READ() - t;
        // The second run of the command went on with the sums, so it only counts for the time
        state[0] = s.sum[0]; state[1] = s.sum[1]; state[2] = s.drift[0]; state[3] = s.drift[1];
    }
    // Once more for the numbers
    memset(s.steps, 0, sizeof s.steps); for (int i = 0; i < N; i++) for (int k = 0; k < 2; k++) { seed = seed * 1103515245 + 12345; s.steps[i][k] = (int)(seed >> 16 & 0x7FFF) - 0x4000 - s.sum[k] / 8; }
    memcpy(steps, s.steps, sizeof steps); data_cache_hit_writeback(steps, sizeof steps);
    rspq_write(overlay, 0, N, PhysicalAddr(steps), PhysicalAddr(theirs), PhysicalAddr(state)); rspq_wait(); sound_mix(&s, s.start + N * 64, ours);
    for (int i = 0; i < N * 2; i++) wrong += ours[i] != theirs[i];
    r[0] = cpu / 200; r[1] = given / 200; r[2] = rsp / 200; r[3] = wrong; r[4] = N;
    debugf("MIX cpu ticks %lu, for the RSP %lu, RSP %lu, wrong %lu of %d\n", r[0], r[1], r[2], wrong, N * 2);
    console_end(200);
}
