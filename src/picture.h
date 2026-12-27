#pragma once
#include "gb.h"

typedef struct { uint8_t lcdc, stat, scy, scx, ly, lyc, dma, bgp, obp0, obp1, wy, wx, window, pad[3]; } line_t;
enum { GB_WIDTH = 160, GB_HEIGHT = 144, BATCHES = GB_HEIGHT };

// 160x144 color numbers of the last finished frame, and its registers per line. The LCD shows white while blank.
typedef struct { uint8_t *pixels; line_t *lines; uint32_t number; bool blank; } picture_t;

void picture_init(void);
picture_t picture_last(void);
void picture_sprites(mem_t *m);                     // Counts what sprites add to phase 3
uint32_t picture_time(mem_t *m);                   // Ticks the RSP takes for the lines of the last frame, for tests
extern uint32_t gPictureWait, gPictureBatches;     // Ticks the CPU waited for the RSP, lists sent
