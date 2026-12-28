#pragma once
#include <stdint.h>

// Sound out. Pieces of up to 1,024 stereo samples wait here, the console's interrupt takes one after the other.
// An own driver: the player has to know how much is left, to the sample.
enum { PIECE = 1024 };
void speaker_open(int rate);
int16_t *speaker_room(void);            // Where the next piece goes
void speaker_play(int samples);         // An even number
int speaker_left(void);                 // Samples that wait or play
extern uint32_t gSpeakerDry;            // How often there was nothing to play
