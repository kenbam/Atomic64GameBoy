# A Game Boy core for the N64

So far this is only the CPU, with tests and a bench. No picture, no sound.

- `asm/` is the CPU of [gb64](https://github.com/lambertjamesd/gb64) by James Lambert, with two later changes by UsaRandom, taken from [gb64-next](https://github.com/UsaRandom/gb64-next) commit `43c138d99ed5d63303da14e2a5e37b9569c701c0`, MIT (`asm/LICENSE`). Our changes are marked `local:` and are single commits.
- `src/gb.c` is our own: memory map, bank switching, the stubs that the CPU calls.
- `tests/pack.py` packs the [SM83 tests](https://github.com/SingleStepTests/sm83) of SingleStepTests, commit `f9c30210245dd691661db39f5ace022c465ecc2f`, MIT. The tests are data and not in this repository.
- The build uses libdragon and the toolchain of the menu, and nothing from Nintendo's development kit.

`make APP=bench` wants a game as `filesystem/game.gb` and prints the time per frame. `make APP=sm83` wants the packed tests as `filesystem/sm83.bin`. `make APP=lab` runs a small program of our own and the tests on a console. `COUNT=1` counts instructions and is a little slower. Games stay out of the repository.

[The plan for the whole emulator](docs/design.md)
