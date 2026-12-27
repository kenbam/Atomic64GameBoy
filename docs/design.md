# The Game Boy emulator on one page

The CPU needs 1.5 to 5.5 ms of a 16.7 ms frame in five games. The RSP draws the picture beside it. Color games in double speed fit too: the heaviest of ten needs 8.6 ms for the CPU. Sound is still missing. The five games were measured in gopher64-t. Our own test program took 3.88 ms on a console and 4.39 ms there, so the console should be a little faster. Numbers marked *estimate* are not measured.

## Time per frame

| Part | Runs on | Time |
|---|---|---|
| CPU, normal speed | VR4300 | 1.5 to 5.5 ms, measured without picture and sound |
| CPU, double speed | VR4300 | 2.1 to 8.6 ms, some frames of Shantae 11 to 12 ms, loading up to 20 ms |
| Lists for the picture | VR4300 | 0.7 to 1.5 ms |
| Picture | RSP | 3.4 to 5.7 ms beside the CPU |
| Scaling | RDP | not built yet |
| Sound | VR4300 | about 1 ms, *estimate* |

Jumping over loops that only wait does not help. We tried it, exact to the cycle, for loops that read one register or byte of work RAM and test it. Donkey Kong Country became 7 % faster and Mega Man Xtreme 2 1 %. Shantae became 4 % slower, because the check costs time in every short loop and its own waiting loop also computes random numbers, so it can't be skipped. The code is gone again.

## Memory

| | 4 MB | 8 MB |
|---|---|---|
| Program, libdragon, stacks | 0.6 MB | 0.6 MB |
| Three pictures 320x240, 16 bits | 0.45 MB | 0.45 MB |
| Work, video and save RAM, line lists, sound | 0.4 MB | 0.4 MB |
| Game | about 2.4 MB | about 6.4 MB |

A game that fits is loaded completely at the start. A larger one keeps bank 0 and uses the rest for 16 KB banks, oldest out first. A missing bank costs about 3 ms at the default cartridge speed, so the start fills the memory with the first banks. An N64 without Expansion Pak plays everything.

## Picture

The CPU core reports the start of each line. We store the picture registers for that line in a list of 144 entries. The RSP turns the list, video RAM and sprites into 160 pixels a line, in batches of eight, in our own microcode. The RDP will scale the finished picture.

The first write to video RAM after a line waits until the RSP has drawn all lines so far, then writes go straight to memory until the next line. Sprites are copied for each batch, so a write to them only sends the lines so far. The first picture after the LCD was switched on stays white, as on the console.

What a game changes in the middle of a line is seen from the next line on. gb64's own picture code is not used: it depends on Nintendo's kit and on a signal register that belongs to libdragon's queue.

## Sound

Register writes go into a list with their cycle. Once per frame the VR4300 makes the four channels at the output rate, in C, from that list. Reads of the channel status are answered from the cycle count. If this takes more than 1.5 ms, it moves to the RSP.

## Color

Double speed, the two video banks, eight work RAM banks, palettes and block copies are already in the CPU code. Ten games ran without crashing except Metal Gear Solid, which is open again after a fix. A line's colors go into the line list, because games change palettes between lines.

## Saves and clock

The menu gives both systems 128 KB of FlashRAM. The game's save RAM starts at offset 0, as in other emulators, so files can be exchanged with a PC. Cartridges with a clock have at most 32 KB, and the 48 bytes for the clock follow it, the common format of PC emulators. The core writes one second after the game closed its save RAM, only changed blocks, and never while the picture waits.

Saves of gb64 begin with `SVID` and hold a compressed state. The core must recognize them, take the save RAM out, and leave the file alone if that fails. The same holds for any save it does not recognize: it is never overwritten. The time comes from the clock of the cartridge or the N64. Without one the clock stands still while the console is off.

## Start from our menu

Nothing changes in the menu. It loads `/menu/emulators/gb.v64` or `gbc.v64`, puts the game at cartridge offset `0x200000` and the save into FlashRAM. We ship one build under both names, below 2 MB. The core takes the size, the cartridge type and Color support from the game's header at `0x200134`.

