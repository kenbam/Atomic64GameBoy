# Atomic64 Game Boy

A Game Boy and Game Boy Color emulator for the Nintendo 64, with sound, color and saves. It is made for [Atomic64Menu](https://github.com/kenbam/Atomic64Menu) on a SummerCart64.

**[Download the latest build](https://github.com/kenbam/Atomic64GameBoy/releases/tag/latest-build)**. It is replaced with every tested build. Copy `atomic-gb.z64` to `menu/emulators` on the card, and choose it in the settings of the menu under **Game Boy emulator**. That needs menu 1.3.0 or newer. Games are not included.

821 of 823 games of a collection ran in an N64 emulator, without a person playing them. The other two need a chip that is missing here. On a console, the heaviest Color game known loses a few pictures while it loads. Wait 10 seconds after you save in a game before you press RESET or switch off.

- `asm/` is the CPU of [gb64](https://github.com/lambertjamesd/gb64) by James Lambert, with two later changes by UsaRandom, taken from [gb64-next](https://github.com/UsaRandom/gb64-next) commit `43c138d99ed5d63303da14e2a5e37b9569c701c0`, MIT (`asm/LICENSE`). Some of the changes made here are marked `local:`. `tests/origin.py` counts all of them.
- `src/player.c` is the program that the menu starts. `src/run.c` has the loop of a frame.
- `src/gb.c` and `src/cart.c` have the memory map, bank switching, MBC1, 2, 3 with clock and 5.
- `src/save.c`, `src/battery.c` and `src/flash.c` keep the save of a game in FlashRAM.
- `src/sound.c` has the four channels, `src/speaker.c` the output, `src/screen.c` the scaling and the border.
- `src/rsp_lines.S`, `src/picture.c` and `asm/_picture.s` draw the lines on the RSP.
- `tests/reference.c` runs the same game in [SameBoy](https://github.com/LIJI32/SameBoy) by Lior Halphon, commit `ea667ad79aa28409f034b1fd6da7304e1844750d`, Expat license, as the reference for pictures and instructions. SameBoy is not in this repository.
- Two free picture tests by Matt Currie, MIT: [dmg-acid2](https://github.com/mattcurrie/dmg-acid2) 1.0 (SHA-256 `464e14b7d42e7feea0b7ede42be7071dc88913f75b9ffa444299424b63d1dff1`) and [cgb-acid2](https://github.com/mattcurrie/cgb-acid2) 1.1 (`197fb0bcec544f0400527fc707e0a94f55435974986e6986b424ace5de81720e`).
- `tests/pack.py` packs the [SM83 tests](https://github.com/SingleStepTests/sm83) of SingleStepTests, commit `f9c30210245dd691661db39f5ace022c465ecc2f`, MIT. The tests are data and not in this repository.
- The build uses the [Reality Dev Kit](https://github.com/n64brew/realitydevkit) and the toolchain of the menu, and nothing from Nintendo's development kit.

`make APP=player PICTURE=1` builds the player. The game goes behind it at 2 MB. `make APP=bench` wants a game as `filesystem/game.gb` and prints the time per frame. `make APP=sm83` wants the packed tests as `filesystem/sm83.bin`. `make APP=lab` runs a small test program and the tests on a console. `make APP=shots PICTURE=1` prints every 60th picture, `make APP=trace COUNT=3` every instruction. `make APP=play PICTURE=1 LAB=1` plays 2,400 frames on a console and leaves times and sums of pictures. `COUNT=1` counts instructions and is a little slower. Games stay out of the repository.

[How it works, how fast it is and what is still wrong](docs/design.md)

## License

MIT, see [LICENSE](LICENSE). The CPU code in `asm/` keeps the MIT license and copyright of gb64, see [asm/LICENSE](asm/LICENSE).
