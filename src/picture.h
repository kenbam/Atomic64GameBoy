#pragma once
#include "gb.h"

typedef struct { uint8_t lcdc, stat, scy, scx, ly, lyc, dma, bgp, obp0, obp1, wy, wx, window, palette, pad[2]; } line_t;
enum { GB_WIDTH = 160, GB_HEIGHT = 144, BATCHES = GB_HEIGHT };

// 160x144 color numbers of the last finished frame, below 65. A line's palette is a place in colors, which are RGBA 5551
// and in memory for the RDP. The LCD shows white while blank.
typedef struct { uint8_t *pixels; line_t *lines; uint16_t (*colors)[68]; uint32_t number; bool blank; } picture_t;

void picture_init(void);
picture_t picture_last(void);
// With gPictureLate on, the CPU never waits for the RSP: a picture that would need it is not drawn, and picture_last
// gives the one before. gPictureSkip leaves the next pictures out.
extern bool gPictureLate, gPictureSkip;
// While the RDP reads a picture, the RSP must not draw over it.
void picture_hold(picture_t p);
void picture_release(void);
extern uint32_t gPictureSkipped;
extern uint16_t gShades[4];                        // White to black on the first Game Boy
void picture_sprites(mem_t *m);                     // Counts what sprites add to phase 3
uint32_t picture_time(mem_t *m);                   // Ticks the RSP takes for the lines of the last frame, for tests
extern uint32_t gPictureWait, gPictureBatches, gPictureTicks;     // Ticks the CPU waited for the RSP, lists sent, ticks spent in here
extern uint32_t gPictureBlocks, gPictureFull;     // Changed pieces of video RAM, and how often there was no room for them
