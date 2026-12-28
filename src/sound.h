#pragma once
#include <stdbool.h>
#include <stdint.h>

// Time is in steps of 2,097,152 per second, 64 for each sample at 32,768 Hz. It wraps, so only differences count.
enum { SOUND_RATE = 32768, SOUND_STEP = 64, SOUND_ROOM = 1024 };

typedef struct {
    bool active, dac, running;          // running: the steps go on, also without a sound
    bool single, quiet;                 // Square: the next step stands alone, no sound before the first one
    bool timed;                         // The length counts
    bool rising, tick, last_tick, stopped;  // Envelope
    uint8_t volume, countdown;          // Envelope
    uint8_t index, bit, byte, shift;    // Square, wave
    bool narrow, was_off, stale, latch; // Noise. was_off: the last trigger had no converter. stale: the next step takes latch
    uint8_t divisor;
    uint16_t length, period, state, count;
    uint16_t left; uint8_t delay;       // Square on a Color: steps to go when it stopped
    bool fresh;                         // It stopped in the cycle of a step: a new pitch still counts from the start
    uint32_t next, settled;             // Time of the next step. settled: when the start is over
    int level, gain[2], out[2];
} channel_t;

typedef struct {
    int32_t steps[SOUND_ROOM + 3][2];   // What changes in each sample, left and right
    int32_t sum[2], drift[2];
    uint32_t start;                     // Time of the first sample in steps
    channel_t channel[4];               // Square, square, wave, noise
    uint8_t regs[0x30];                 // FF10 to FF3F
    bool color, on, high;               // high: the bit of DIV that clocks the lengths and envelopes
    uint8_t divider, skip, sweep;
    bool sweep_down;
    uint16_t shadow;
    uint32_t event, turned_on, ready;   // ready: when the first sum of the sweep is there
} sound_t;

void sound_start(sound_t *s, uint32_t time, bool color);
void sound_write(sound_t *s, uint32_t time, int addr, int value);   // FF10 to FF3F
void sound_div(sound_t *s, uint32_t time);                          // A write to DIV
void sound_run(sound_t *s, uint32_t time);                          // Brings NR52 in regs up to date
int sound_mix(sound_t *s, uint32_t time, int16_t *out);             // All whole samples up to time, an even number
void sound_finish(sound_t *s, uint32_t time);                       // The part of sound_mix before the mix
