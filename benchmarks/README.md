# How fast is the emulator?

```sh
scripts/benchmark.sh                     # play all games and compare with the original
scripts/benchmark.sh --runs 1            # a quick look
scripts/benchmark.sh --lto               # built like the Android app
scripts/compare-replays.sh <commit>      # check that nothing else changed
```

The benchmark plays the games in `roms/` with the button presses in `games/`. It measures only
`Console::runFrame()`: no window, speaker, files or waiting. For each game it skips the title
screens and 300 more frames, then measures 3000 frames. It does that 5 times. Games that you do
not have are skipped.

## Results

Average time per frame in milliseconds, on an Apple M5. "Before" is commit `197d6d0`. Both
versions were measured right after each other, game by game.

| Game | Mapper | Before | After | Faster | Before (LTO) | After (LTO) | Faster (LTO) |
|---|---|---|---|---|---|---|---|
| Battletoads | 7 | 2.152 | 0.349 | 6.2x | 1.199 | 0.233 | 5.1x |
| DuckTales | 2 | 2.348 | 0.303 | 7.8x | 1.255 | 0.211 | 6.0x |
| Gradius | 3 | 2.250 | 0.282 | 8.0x | 1.210 | 0.201 | 6.0x |
| Super Mario Bros. | 0 | 2.150 | 0.266 | 8.1x | 1.075 | 0.194 | 5.5x |
| Super Mario Bros. 2 | 4 | 2.263 | 0.319 | 7.1x | 1.275 | 0.243 | 5.2x |
| Super Mario Bros. 3 | 4 | 2.287 | 0.350 | 6.5x | 1.225 | 0.246 | 5.0x |
| Zelda | 1 | 2.213 | 0.305 | 7.3x | 1.197 | 0.215 | 5.6x |
| **Average** | | | | **7.2x** | | | **5.5x** |

**The LTO columns matter for the DragonBoard.** LTO (link-time optimization) lets the compiler
optimize across files. The Android app already used it, so part of the 7.2x is not new there.
We have not measured on the board. Its processor is much simpler than an M5, so expect a
different number.

## Where the time went before

The top 20 functions, from macOS's `sample` tool and four games. "Self" is time in the function
itself. "Total" includes everything it calls.

| Self | Total | Function | | Self | Total | Function |
|---|---|---|---|---|---|---|
| 7.9% | 12.0% | `Ppu::updateBackground` | | 2.4% | 2.5% | `Sprites::pixel` |
| 7.4% | 44.9% | `Ppu::tick` | | 2.4% | 5.5% | `Pulse::output` |
| 6.5% | 6.5% | `PpuTiming::dot` | | 2.3% | 2.3% | `PpuTiming::isPictureLine` |
| 6.0% | 11.3% | `Background::fetch` | | 2.1% | 2.1% | `FrameCounter::tick` |
| 4.4% | 4.4% | `PpuTiming::advance` | | 2.1% | 3.8% | `NesBus::read` |
| 3.9% | 18.1% | `Apu::tick` | | 2.0% | 39.8% | `resolveOperand` |
| 3.9% | 6.7% | `Ppu::combinePixels` | | 2.0% | 2.6% | `Sprites::fetch` |
| 2.9% | 2.9% | `LengthCounter::active` | | 1.2% | 1.2% | `Noise::tick` |
| 2.8% | 4.4% | `PpuMemory::fetch` | | 1.2% | 1.2% | `Sweep::mutes` |
| 2.4% | 2.4% | `PpuTiming::isAt` | | 1.2% | 3.1% | `Ppu::updateSprites` |

By total time: `Console::runFrame` 100%, `Console::step` 99.5%, `Cpu::step` 84.2%,
`ClockedBus::read` 77.8%, `Clock::beginCycle` 52.3%, `Ppu::tick` 44.9%, `resolveOperand` 39.8%,
`Clock::endCycle` 25.8%, `Apu::tick` 18.1%, `Cpu::execute` 13.5%, `Ppu::updateBackground` 12.0%,
`ClockedBus::idle` 11.9%, `Background::fetch` 11.3%, `Ppu::drawPixel` 10.2%, `Clock::passCycle`
8.1%, `Ppu::combinePixels` 6.7%, `PpuTiming::dot` 6.5%, `Pulse::output` 5.5%,
`PpuTiming::advance` 4.4%, `PpuMemory::fetch` 4.4%.

Ranked list of problems:

1. **The PPU ran one dot at a time** (45%): 89,342 times per frame, asking each time where it is.
2. **The APU ran in every CPU cycle** (18%), although its output rarely changes.
3. **The interrupt lines were checked in every cycle**, although they change a few times per frame.
4. **Every byte of the program took three virtual calls** and a calculation of its bank.

There were no memory allocations worth mentioning.

## What we changed

How much faster than the original after each step (without and with LTO):

| Step | Faster | LTO |
|---|---|---|
| 1. The PPU and APU catch up in batches | 3.9x | 3.5x |
| 2. Smaller batches, and counting lines until an IRQ | 3.9x | 3.5x |
| 3. A table of the cartridge's banks | 5.0x | 4.8x |
| 4. Status reads without catching up, and a list of sprites for each line | 6.7x | 5.8x |
| 5. Empty tiles, and small functions in headers | 7.6x | 5.8x |

These are quick measurements with fewer frames, so they differ a little from the results above.

1. **Batches.** The CPU runs ahead while the other chips wait. They catch up when the CPU uses one
   of their registers, or when something is about to happen that the CPU could notice
   (`Clock`, `Ppu::dotsUntilEvent()`, `Apu::cyclesUntilEvent()`). The PPU then draws 8 pixels at
   once (`Ppu::run()`), and the APU jumps to the next moment when a channel changes (`Apu::run()`).
2. **Counting lines.** The MMC3 mapper interrupts the CPU after some lines. It knows how many are
   left, so we need not stop at every one. This step alone helps little.
3. **Bank table.** Where a bank is only changes when the program switches it. `BankTable` holds
   the answers.
4. **Waiting loops.** Gradius asks for the PPU's status 1,500 times per frame while it waits for
   sprite zero. We work out when the answer can change next, and do not stop the PPU before that.
   The sprites of each line are also worked out once, instead of looking at all 64 every time.

We tried to remember the sums in `Sampler` too. It gained only 2%, so we removed it again.

## How we know that it still does the same

- `Console::step()` still runs everything in every cycle. Tests compare it with `runFrame()` for
  all public test ROMs, and compare batches with single dots and cycles after random writes.
- `scripts/compare-replays.sh` compares two versions: picture, every bit of the sound, registers,
  cycles, RAM, save RAM and PPU memory in every frame. With `--step` it also compares every
  instruction. We did this for 117,600 frames of the 7 games, including random button presses.

## What is left

With LTO, running the program now takes about half of the time, the picture a third and the
sound a sixth. Ideas, if the DragonBoard needs them:

- Measure there first. The app logs its speed: `android/device.sh logs`, and look for `NESperf`.
- Connect the CPU straight to `ClockedBus`, to save a virtual call for every byte. Then the CPU
  tests need another way to use their simple memory.
- Add up the sound in whole numbers instead of `float`. That is faster, but changes the
  sound by a tiny amount that nobody can hear.
