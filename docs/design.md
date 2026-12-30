# The Game Boy emulator on one page

The CPU needs 1.5 to 4.1 ms of a 16.7 ms frame in five Game Boy games, and up to 8.5 ms in the heaviest of ten Color games. The RSP draws the picture in 4.5 to 7 ms beside it. Mixing the sound takes the CPU 0.4 to 1 ms.

Times are from a console where it says so, otherwise from gopher64-t. For the CPU the console was 0 to 6 % faster than that emulator, for the RSP about 22 % slower. Numbers marked *estimate* are not measured.

## Time per frame

| Part | Runs on | Time |
|---|---|---|
| CPU, normal speed | VR4300 | 1.5 to 4.1 ms; Wario Land on the console 3.7 ms |
| CPU, double speed | VR4300 | on the console: Shantae 8.4 ms, loading up to 17 ms; Rayman 5.2, Donkey Kong Country 5.0, Mega Man Xtreme 2 4.1 ms |
| Lists for the picture | VR4300 | on the console 0.3 to 0.8 ms, Shantae 2.2 ms |
| Lines of the picture | RSP | on the console 4.4 to 8.5 ms, beside the CPU |
| Sound, register writes | VR4300 | on the console up to 0.2 ms |
| Sound, mixing | VR4300 | on the console 0.4 to 1.0 ms |
| Scaling and border | RDP | on the console 1.9 ms fitted, 6.9 ms at 640x480 |

Jumping over loops that only wait does not help. We tried it, exact to the cycle, for loops that read one register or byte of work RAM and test it. Donkey Kong Country became 7 % faster and Mega Man Xtreme 2 1 %. Shantae became 4 % slower, because the check costs time in every short loop and its own waiting loop also computes random numbers, so it can't be skipped. The code is gone again.

## Memory

| | 4 MB | 8 MB |
|---|---|---|
| Program, libdragon, stacks | 0.6 MB | 0.6 MB |
| Three pictures 320x240, 16 bits | 0.45 MB | 0.45 MB |
| Work, video and save RAM, line lists, sound | 0.4 MB | 0.4 MB |
| Game | about 2.4 MB | about 6.4 MB |

A game that fits is loaded completely at the start. A larger one keeps bank 0 and uses the rest for 16 KB banks, oldest out first. A missing bank costs about 3 ms at the default cartridge speed, so the start fills the memory with the first banks. That is the plan. For now a game has to fit completely: up to 2 MB without Expansion Pak, 4 MB with it. A game that doesn't fit is refused with a page that says why.

## Picture

The CPU core reports the start of each line. We store the picture registers for that line in a list of 144 entries. The RSP turns the list, video RAM and sprites into 160 pixels a line, in batches of eight, in our own microcode. The RDP scales the finished picture.

Writes to video RAM go straight to memory and mark their block of 16 bytes. Before the RSP draws the next lines it gets the marked blocks, and keeps its own copy of video RAM. So the CPU never waits for lines that are not drawn yet. Sprites are copied when they changed. The first picture after the LCD was switched on stays white, as on the console.

The list holds 1,024 blocks per picture, which is all video RAM of a Color game. Ten games never filled it; Shantae needs 139 blocks a picture on average. When it is full, the rest of the picture is left out and the last one stays on the screen. Tests wait for the RSP instead, so that they lose nothing. A game that writes nothing pays nothing: Tetris takes 4.11 ms with the list and 4.12 without.

| Console, no sound, mean and worst | Waiting | List |
|---|---|---|
| Tetris | 4.12 / 4.23 ms | 4.11 / 4.22 ms |
| Link's Awakening | 5.31 / 5.64 ms | 4.21 / 5.44 ms |
| Wario Land | 6.30 / 9.02 ms | 5.16 / 6.22 ms |
| Pokemon Red | 7.61 / 12.01 ms | 6.65 / 11.11 ms |
| Castlevania II | 7.29 / 16.09 ms | 6.15 / 21.70 ms |

These runs don't wait for the next frame, so the RSP falls behind and Castlevania II looks worse than it is. Played at normal speed, with sound, its worst frame takes 13.4 ms.

The place of the code in memory counts, too: both caches of the VR4300 are direct mapped. 448 more bytes in the middle of the core moved everything behind it, and Shantae took 1.3 ms longer per picture. So the core has a fixed size, constants and variables start at borders of 8 KB, and code with time to spare lies at the end. Built with `-DMEASURE`, the player itself plays a recording of buttons and measures its time.

One command per batch was too much for the queue: Shantae sends 55 batches and lost 8 ms a picture to a full queue. The jobs now lie in memory, and one command hands over a third of a picture.

Lines go to the RSP at their end. A new scroll value in the first 13 cycles of drawing counts for the whole line, a later one from the next line on. Other changes in the middle of a line are also seen from the next line on.

gb64's own picture code is not used: it depends on Nintendo's kit and on a signal register that belongs to libdragon's queue.

## Screen

The RDP scales the finished picture. There are three sizes: 160x144 as it is, the full height with smoothing (267x240), and three by three on 640x480. Around it is a plain dark border with a thin line, drawn by us. The colors of each line are kept, because games change them between lines. Lines with the same colors go to the RDP together.

## Sound

The four channels are our own code in C. Each register write first brings the channels up to that cycle. A step in the level of a channel goes into the output as a difference, spread over the samples it touches, so there is no aliasing of the kind that comes from reading the level once per sample. At the end of a frame the differences are added up, with the slow filter of the console behind them. Output is 32,768 samples a second.

The last step was measured on both processors, 548 samples on the console: 0.44 ms on the CPU, or 0.21 ms on the CPU and 0.42 ms on the RSP. It stays on the CPU. The RSP way saves a quarter of a millisecond, but makes the sound wait for a processor that draws the picture for 4 to 8 ms. The RSP version also still gave 276 of 1,096 other values on the console. We did not look for the reason.

Sound has priority. It sets the pace: a frame starts when 1,100 samples are left. Below 700 the picture is left out, and the CPU never waits for the RSP. What remains is a frame whose CPU work alone is longer than 16.7 ms.

## Color

Double speed, the two video banks, eight work RAM banks, palettes and block copies came with the CPU code. Colors can't be written while a line is drawn, as on the console. After a change of speed the CPU stands still for 32,770 cycles. A line's colors go into the line list, because games change palettes between lines. The first ten games we tried all run.

## Saves and clock

The menu gives both systems 128 KB of FlashRAM. The game's save RAM starts at offset 0, as in other emulators, so files can be exchanged with a PC. The 48 bytes for the clock follow it, the common format of PC emulators. A second copy lies at 64 KB and a log at 112 KB. The log says which of the two is good.

A save first goes into the copy, then into the first place, with an entry in the log after each. When the power goes off in between, the start finds the good one. Each page is read back after it was written.

The FlashRAM of the cartridge is slow: erasing 16 KB takes 200 ms on the console. The core never waits for it. It starts one step and looks again later. A save begins when the game has left its save RAM alone for 45 frames, or after 30 seconds at the latest. Writing 32 KB twice then takes about 3.3 seconds on the console, beside the game. The longest step is 5.7 ms. We think that is the copy of the save RAM at the start. In five runs of 40 seconds the sound never ran dry and no picture was left out. Who switches the console off before a save is finished keeps the one before it. Some games use the save RAM as scratch memory. In 40 seconds Pokemon Red had 17 blocks of 16 KB erased and written that way, more than three times as many as any other game we counted. Only blocks that changed are written.

The player only writes to two kinds of content: empty, or surely ours. Ours has an entry in the log for this game, with a checksum that fits what is there. While the log is renewed there is no entry, and then two identical copies count. Everything else stays byte for byte as it was, and a page before the start says that nothing is saved. Another page comes up when a write fails while playing.

A save of a PC emulator has no mark. The player can't tell it from the start of some other format, because the menu has filled the file up to 128 KB with FF and its length is lost. So the game gets it, but nothing is written. Saves of gb64 begin with `GB64` and hold one compressed block. When that is shorter than the save memory of the game, the rest looks empty. An earlier build took such files for plain saves and wrote over them. It looked for `SVID`, which is only in the program of gb64.

What happens with other files, tested with the menu's own code in `tests/size.c`:

| File | What happens |
|---|---|
| none, 0 bytes, or only 00 or FF | a new save starts |
| plain save, whole or cut off | the game gets it, nothing is written |
| gb64, ours for another game, or data behind the save memory of the game | nothing is read or written |
| ours, cut off | goes on if both copies are whole, or else nothing is written |
| shorter than 128 KB | the menu keeps the old one as `.sav.bak`, then the rows above count |
| longer than 128 KB | the menu doesn't start the game |

At most 32 KB fit twice, so cartridges with 64 or 128 KB of save memory can't save. The player says so before the game starts. No game in our test collection of 903 has that much. From what we know it hits the Japanese Pokemon Crystal, and the Game Boy Camera, which doesn't run anyway.

`tests/save.c` cuts the power at every write, from eight starting points, and checks that the older or the newer save is there afterwards: 133,928 checks. With each of ten bugs put in on purpose it fails.

The time comes from the clock of the cartridge or the N64. Without one the clock stands still while the console is off.

## Start from our menu

The next version of [Atomic64Menu](https://github.com/kenbam/Atomic64Menu) starts this player as `/menu/emulators/atomic-gb.z64`, one file for `.gb` and `.gbc`. It puts the game at cartridge offset `0x200000` and the save into FlashRAM. The player takes the size, the cartridge type and Color support from the game's header at `0x200134`.

- **Which emulator it is.** The title in the header, 20 bytes at `0x20` of the file, begins with `Atomic64 Game Boy`. The menu goes by the title and not by the name of the file, and checks it again after loading. gb64 has an empty title. The file has to be in the byte order of the N64 (`80 37 12 40`).
- **Name of the save.** The full file name of the game with `.atomic` behind it: `Game.gb.atomic` or `Game.gbc.atomic`, 128 KB. The type stays in the name because `Game.gb` and `Game.gbc` may lie in one folder. A name like `Game.atomic.sav` would not be ours alone: gb64 would use it for a game called `Game.atomic.gb`. `Game.sav` of gb64 is not touched.
- **A save that is too large** is refused by the menu and stays as it is. A shorter one is copied first and then filled up with `FF`.
- **Older saves.** The copies of `Game.gb.atomic` have a folder of their own, apart from those of `Game.sav`.
- **Setting.** With gb64 on the card as well, **Game Boy emulator** in the settings chooses. With only one of the two, that one starts. Changing it changes no file.

The player itself doesn't know the name of the save. It only sees the FlashRAM and has [its own rule](#saves-and-clock) for what it may write.

On a console, a test game was started twice from the menu, and the power was cut after 40 seconds each time. The second start went on from the save of the first. Not tested on a console yet: the way back to the menu with `RESET`, and older saves of this player. For the console tests, the player and one game are in a single file that starts like any N64 program.

| Button | In the game |
|---|---|
| D-pad or stick | move |
| A, B, Start | the same |
| Z | Select |
| R | size of the picture |

The build must not send commands to the cartridge. libdragon's `rtc_init` does: it looks for the kind of cartridge, and on an SC64 it turns on writing to the game's memory. So `src/clock.c` reads the clock itself. The lab's emulator counted no access to the registers of the SC64, only to the save chip.

`make APP=player EXTRA=-DBY_ITSELF` builds a variant for tests that nobody has to sit next to: it presses A at the first page after 5 seconds and three times in the game, and ignores the controller. Its page and header say so. It must never go to someone who wants to play. `tests/count.py` writes the small game for it.

## What is still different from the real one

Our reference is SameBoy, not a real Game Boy. All 823 games of a collection ran for 2,400 frames, with the same button presses in both. Every 30 frames we compared the memory. Two games are refused, because they need an MBC7 or a HuC cartridge. In 337 of the other 821 the work RAM was the same in all 80 samples. Video RAM was the same in 91 % of all samples. The rest is not all wrong: SameBoy starts with random work RAM and ours is empty, and some games read it before they write it. Alleyway counts as different from the first second on, yet its first 3 million instructions are the same with all registers and cycles. Batman: Return of the Joker is the same for 12 million instructions.

Whole pictures are the same more often. Of 200 pictures from five Game Boy games, 199 are the same in every pixel. The other one is a line in Link's Awakening, see point 2. Of 400 pictures from ten Color games it is 381. Donkey Kong Country has 10 of the 19 others and Shantae 4.

What we know to be different:

1. Games at double speed have little time to spare. Shantae is the heaviest we know. On the console, over 2,400 frames, the player left out 4 pictures while it loaded, and the sound never ran dry. After that a frame takes 14.0 ms on average and 15.8 at worst, of 16.7. Donkey Kong Country takes 10.1 ms and lost 1 picture.
2. A scroll value that is written in the middle of a line is seen from the next line on, or in the whole line if it comes in the first 13 cycles. If the low three bits get smaller by one, the rest of that line is a tile off. BGP in the middle of a line is seen from the next line on.
3. Donkey Kong Country and some other games at double speed leave SameBoy's path after a while, by a cycle or two, and go on with other random numbers. We did not look for the reason in each. All of them ran to the end.
4. A program that reads the request bit of an interrupt instead of taking the interrupt can see it 1 to 3 cycles late. That is all that `tests/timer.py` finds in 672 writes to the registers of the timer. When an interrupt is taken, it's in the same cycle as in SameBoy, in all but 3 of 216 cases that we measured. Those are one cycle off: LYC 153 while the CPU sleeps, and phase 2 after a game went back from double to normal speed.
5. The length of phase 3 agrees with SameBoy in 143,000 random lines, except with a window at the very edge of the screen. A game that turns the window off in the middle of a picture gets one cycle more on a first Game Boy. Star Saver does.
6. When a second interrupt comes in the five cycles in which the CPU jumps to the first, SameBoy takes the more important one. Ours stays with the first and takes the other one afterwards. Ishido does this after 13 seconds.
7. The infrared port and the link cable do nothing. MBC7, HuC1, HuC3 and the Game Boy Camera are not supported.
8. Games of 8 MB, and games of 4 MB without an Expansion Pak, are refused with a page that says why.

`tests/line.py`, `tests/irq.py`, `tests/race.py`, `tests/timer.py`, `tests/regs.py` and `tests/sleep.py` write the programs for the times, `tests/phase.c` compares phase 3, and `src/many.c` runs many games in a row. `src/steps.c` runs each game twice, a whole frame in one go and one instruction at a time, and both have to agree after every frame.

## Where the code comes from

The CPU in `asm/` is the only code that is not ours. It is gb64 by James Lambert with changes by UsaRandom, from gb64-next commit `43c138d99ed5d63303da14e2a5e37b9569c701c0`, MIT. Of its 4,709 lines with content, 3,791 are unchanged from there. Everything in `src/` and `tests/` is our own. For the details of the sound, `src/sound.c` follows what SameBoy (Expat license) does and what Pan Docs describe; no code was copied.

| File in `asm/` | Lines from gb64 | Ours | What it does |
|---|---|---|---|
| `_cpu_inst_0.s` to `_cpu_inst_F.s` | 1,332 | 24 | the instructions, 16 files |
| `_registers.s` | 595 | 235 | I/O registers, timer, sprites, palettes, Color copies |
| `_stopping_point.s` | 501 | 166 | event queue, interrupts, HALT, speed switch |
| `_math.s` | 280 | 0 | arithmetic and flags |
| `_cpu_inst_table.s` | 258 | 0 | table of instructions |
| `_memory.s` | 193 | 66 | reads and writes, bank switching |
| `cpu.s` | 194 | 28 | the loop, calls and returns |
| `_cpu_inst_prefix.s` | 163 | 1 | instructions behind CB |
| `memory.inc` | 156 | 5 | places in memory |
| `registers.inc` | 94 | 4 | names of registers |
| `_branch.s` | 25 | 0 | jumps |
| `_cart.s` | 0 | 37 | clock of the cartridge, 2 KB save RAM |
| `_lcd.s` | 0 | 128 | picture phases |
| `_picture.s` | 0 | 161 | marks for video RAM, sending lines |
| `_sound.s` | 0 | 63 | calls into the sound |

`python tests/origin.py FOLDER` counts again, with the `asm` folder of gb64-next. The code for the MBC7, the debugger and the old clock is gone.

gb64's repository says MIT. We have not checked its lines against other sources. To know the origin completely we would have to write the CPU ourselves: about 1,800 lines for the instructions and arithmetic, 1,300 for registers and events. The tests for that exist.
