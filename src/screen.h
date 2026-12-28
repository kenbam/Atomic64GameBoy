#pragma once
#include "picture.h"

// Whole: every dot is one on the screen, 160x144. Fitted: the full height, 267x240, smoothed.
// Large: three by three on 640x480, which is interlaced.
typedef enum { SCREEN_WHOLE, SCREEN_FITTED, SCREEN_LARGE } screen_t;
void screen_open(screen_t mode);        // Also to change the size
void screen_close(void);
bool screen_show(void);         // The newest finished picture. false: nothing new, or no buffer is free
uint32_t screen_rdp_ticks(void);        // The RDP's work since the last call
