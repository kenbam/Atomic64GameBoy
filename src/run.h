#pragma once
#include "gb.h"
#include "screen.h"

// Plays the game in real time. The sound sets the pace: a frame starts when AHEAD samples are left, and with fewer than
// LOW it gets no picture.
enum { AHEAD = 1100, LOW = 700 };
// For code that has time. It lies behind everything else, so a change in it moves nothing in the caches
#define COLD __attribute__((section(".gnu.linkonce.t.main")))
typedef struct { uint32_t waited, game, saving, mixing, showing, all, rdp; int left, samples; int16_t *sound; } run_t;      // The last frame, in ticks. left: samples at its start
extern run_t gRun;
void run_start(screen_t mode);
void run_frame(cpu_t *cpu, mem_t *mem, uint8_t pad, int extra_ms);     // extra_ms: more work, for tests
