# NES emulator

An NES emulator in plain C++17, written to learn how a CPU and the hardware
around it work.

## Setup (macOS)

```sh
xcode-select --install     # compiler and clang-format, if you don't have them
brew install bazelisk      # provides the `bazel` command
scripts/setup.sh           # turns on formatting at commit time (once per clone)
```

## DragonBoard 410c (Android)

For the stock Android 5.1.1 build 90, see [Android setup](android/README.md)
before installing. Once the Mac is configured, `./android/deploy.sh --roms --buttons --reboot`
deploys the emulator and games, installs the GPIO setup in the system post-boot
script and verifies startup after reboot. Use `./android/deploy.sh` for app updates.

## Playing a game

Put your `.nes` files in `roms/`, then:

```sh
bazel run -c opt //src/app:nes
```

After a short animation, which any button skips, a menu shows your games. Choose
one with Up and Down and start it with B. To go back to the menu, press Start and
Select together. That also saves the game. To quit, close the window.

Everything works with the 8 buttons of an NES controller. On the keyboard they are:

| Key | Button |
|---|---|
| Arrow keys | Up, Down, Left, Right |
| X | A |
| Z | B |
| Enter | Start |
| Right Shift | Select |

The first build takes a minute or so because it includes SDL 2, the library that
opens the window. You don't need to install it.

Games that use mapper 0, 1, 2, 3, 4 or 7 can run. If a game needs another one, the
menu says so.

If the cartridge had a battery, the game is saved every few seconds and when you
stop playing: `roms/game.nes` saves to `saves/game.sav`. Two games with the same file
name would share a save, so give them different names. To start from the
beginning, delete the `.sav` file. Git ignores what is inside both folders.

## Everyday commands

| Command | What it does |
|---|---|
| `bazel test //...` | Build everything and run all the tests |
| `scripts/benchmark.sh` | Measure the speed, see [benchmarks](benchmarks/README.md) |
| `scripts/format.sh` | Format all C++ files |
| `scripts/format.sh --check` | Report badly formatted files without changing them |

C++ files are formatted automatically when you commit. GitHub Actions checks the
formatting and runs the tests on every pull request.

## Test ROMs

The tests in `tests/roms` run real NES test programs on the whole console. Bazel
downloads them the first time, so that run needs an internet connection. They
are not stored in this repo.

- `nestest` is compared with a published log of a correct CPU: every register and
  the cycle count, before each of its 8,991 instructions.
- `instr_test-v5` tries every kind of instruction with many different inputs.
- `instr_misc` and `cpu_reset` check addresses that wrap around and the reset
  button.
- `blargg_ppu_tests`, `ppu_vbl_nmi`, `sprite_hit_tests`, `sprite_overflow_tests`,
  `oam_read`, `oam_stress` and `ppu_open_bus` check the graphics chip.
- `apu_test`, `apu_reset` and `blargg_apu` check the timing of the sound chip.
- `apu_mixer` checks how the sound channels are combined. We measure how loud the
  result is.
- `instr_timing` measures how long each instruction takes.
- `mmc3_test_2` and `mmc3_irq_tests` check when mapper 4 interrupts the CPU. The
  versions of `apu_test`, `ppu_vbl_nmi` and `instr_test-v5` that put all their
  programs into one cartridge check mapper 1.

These do not pass yet, so the tests leave them out:

| ROM | Why |
|---|---|
| `sprite_overflow_tests` 3 and 4 | They check the exact moment of sprite overflow, and a bug in the real chip |
| `ppu_read_buffer` | Needs the extra bus reads that some instructions make |
| `power_up_palette` | Expects the colors that were in one particular NES when it was switched on |
| `instr_misc` 03 and 04 | Need the extra bus accesses that some instructions make |
| `cpu_interrupts_v2` | Checks the exact moment when an interrupt starts, for example right after `CLI` |
| `sprdma_and_dmc_dma` | Copying sprites while a recorded sound plays takes 1 or 2 cycles too many or too few |
| `dmc_dma_during_read4`, except `dma_2007_write` | Checks a bug in the real chip: recorded sounds can disturb reading a controller or `$2007` |
| `mmc3_test_2` 6 and `mmc3_irq_tests` 5 | They expect a rarer version of the MMC3 chip, which interrupts at slightly different times. No emulated chip can pass both these and the ones above |

The tests in `tests/end_to_end` use the emulator like a player does: they press
buttons and compare the picture with one that we checked by eye. If a picture
changes, the test saves it as an image in `bazel-testlogs/tests/end_to_end`.

## How the code is laid out

Each part is its own Bazel library with its own tests, in the matching folder
under `tests/`.

| Part | What it does |
|---|---|
| `src/memory/bus.h` | How the CPU reads and writes memory |
| `src/memory/flat_memory` | 64 KB of plain RAM for running the CPU on its own |
| `src/memory/nes_bus` | The real NES memory map: RAM, plus sockets for the other hardware |
| `src/cartridge/cartridge.h` | What is inside a cartridge: ROM, RAM, mapper number, mirroring |
| `src/cartridge/ines_header` | Reads and checks the 16-byte header of a `.nes` file |
| `src/cartridge/ines_loader` | Turns a `.nes` file into a cartridge |
| `src/mapper/mapper` | What all cartridge circuits (mappers) have in common |
| `src/mapper/nrom`, `uxrom`, `cnrom`, `axrom` | Simple mappers that switch one thing at a time: numbers 0, 2, 3 and 7 |
| `src/mapper/mmc1` | Mapper 1: switches the program, the tiles and the mirroring |
| `src/mapper/mmc3` | Mapper 4: switches smaller pieces, and can interrupt the CPU at a chosen line |
| `src/mapper/bank_table.h` | Remembers where the cartridge's banks are, to find bytes quickly |
| `src/mapper/mapper_factory` | Picks the right mapper for a cartridge |
| `src/console/console` | The whole NES: loads a game, connects the parts and runs them |
| `src/console/clock`, `clocked_bus` | Keep the PPU and the APU in step with the CPU, in batches where possible |
| `src/console/interrupt_lines` | The NMI and IRQ wires into the CPU |
| `src/app/main`, `app` | The program you run: connects the menu, the console, the window, the speaker and the keyboard |
| `src/app/window` | Shows the picture with SDL 2 |
| `src/app/speaker` | Plays the sound with SDL 2 |
| `src/app/keyboard` | Which key is which button |
| `src/app/frame_timer` | Keeps the game at the speed of a real NES |
| `src/menu/splash` | The animation when the emulator starts |
| `src/menu/menu` | The list of games, with a cursor |
| `src/menu/game_list` | Finds the games in a folder |
| `src/menu/text` | Draws letters into a picture |
| `src/save/save_file` | Reads and writes save files |
| `src/ppu/ppu` | The graphics chip (PPU) and its registers at `$2000-$2007` |
| `src/ppu/ppu_memory` | What the PPU sees: tiles, nametables with mirroring, palettes |
| `src/ppu/background` | Fetches the background's tiles and draws their pixels |
| `src/ppu/sprites` | Picks the sprites for each line and draws their pixels |
| `src/ppu/frame`, `colors` | A finished picture, and its colors in RGB |
| `src/ppu/ppu_timing` | Which line and dot of the picture the PPU is at |
| `src/ppu/scroll_registers` | The position in the background, for scrolling |
| `src/ppu/sprite_memory` | The list of 64 sprites |
| `src/ppu/open_bus` | Values left over on the PPU's wires |
| `src/apu/apu` | The sound chip (APU) and its registers |
| `src/apu/pulse`, `triangle`, `noise`, `dmc` | Its 5 channels (there are two pulse channels) |
| `src/apu/length_counter`, `envelope`, `sweep` | Change a channel's length, volume and pitch |
| `src/apu/frame_counter` | Tells the channels when to change, and can interrupt the CPU |
| `src/apu/mixer` | Combines the channels into one sound |
| `src/apu/sampler` | Turns that into the samples that a computer plays |
| `src/io/io_registers` | The registers at `$4000-$4017`: sound chip, controllers, DMA |
| `src/io/controller` | A controller, which reports its 8 buttons one at a time |
| `src/io/oam_dma` | Copies sprite data while the CPU is paused |
| `src/cpu/registers` | The CPU's registers and flags |
| `src/cpu/alu` | Arithmetic and shifts |
| `src/cpu/addressing` | Finds the address an instruction works on |
| `src/cpu/opcodes` | Table of what each of the 256 opcode bytes means |
| `src/cpu/cpu` | The fetch, decode, execute loop, the stack and interrupts |
| `src/cpu/instructions.cpp` | What each instruction does |

The CPU runs one whole instruction at a time and reports how many cycles it
took. It does not copy every bus access a real chip makes along the way. Still,
the other chips move on with every byte that the CPU reads or writes, so games
see their status at the right moment.
