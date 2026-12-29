#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "src/apu/apu.h"
#include "src/cartridge/cartridge.h"
#include "src/console/clock.h"
#include "src/console/clocked_bus.h"
#include "src/console/interrupt_lines.h"
#include "src/cpu/cpu.h"
#include "src/io/controller.h"
#include "src/io/io_registers.h"
#include "src/io/oam_dma.h"
#include "src/mapper/mapper.h"
#include "src/memory/nes_bus.h"
#include "src/ppu/frame.h"
#include "src/ppu/ppu.h"

// A whole NES with a cartridge in it, switched on and ready to run.
//
// This class owns the hardware, connects it, and decides whose turn it is. How
// each part works is up to that part. To play another game, make a new Console.
class Console {
  public:
    // Loads a .nes file. If its cartridge has a battery, saved progress is kept
    // in `saveFolder`: "roms/zelda.nes" uses "zelda.sav" there. Throws
    // CartridgeError if we cannot run the game, or SaveFileError if it has a
    // save file that we cannot use.
    Console(const std::string& romPath, const std::string& saveFolder);

    // Uses a cartridge that is already in memory. Without a save path, progress
    // is lost at the end, even if there is a battery.
    explicit Console(Cartridge cartridge, const std::string& savePath = "");

    // Switching the console off saves the game, as a battery would.
    ~Console();

    // The parts point at each other, so a copy would be wired to the original.
    Console(const Console&) = delete;
    Console& operator=(const Console&) = delete;

    // Presses the reset button. RAM keeps its contents, as on a real NES.
    void reset();

    // Does the next thing the CPU has to do: either start an interrupt handler
    // or run one instruction, plus the DMA it may have asked for. Returns how
    // many CPU cycles that took.
    int step();

    // Runs until the next picture is complete.
    void runFrame();

    // The latest picture. Look at it right after runFrame().
    const Frame& frame() const;

    // The sound since the last call: kSampleRate samples per second, between -1
    // and 1.
    std::vector<float> takeSamples();

    // Writes the save file now, if this game has one and its memory changed. Call
    // this now and then, so that a crash does not lose everything. Throws
    // SaveFileError if it fails.
    void saveGame();

    // All CPU cycles since the console was switched on.
    uint64_t cpuCycles() const;

    // Press and release buttons here.
    Controller& controller1();
    Controller& controller2();

    // Direct access to the parts, for tests and debugging tools. Using the bus
    // takes no time here, but it can have side effects, just as for the CPU.
    Cpu& cpu();
    NesBus& bus();
    Ppu& ppu();
    Apu& apu();
    InterruptLines& interrupts();

  private:
    // Returns the cycles used, or 0 if there was no interrupt to handle.
    int handleInterrupt();

    // Passes the time that the CPU says it needed since `start`. Part of it has
    // already passed while it used the bus. Waiting for the DMC comes on top.
    void finishCycles(uint64_t start, int cycles, uint64_t waitedBefore);

    std::string savePath_;  // empty if this game does not save
    std::unique_ptr<Mapper> mapper_;
    std::vector<uint8_t> lastSavedRam_;
    NesBus bus_;
    Ppu ppu_;
    Apu apu_;
    OamDma oamDma_;
    Controller controller1_;
    Controller controller2_;
    IoRegisters ioRegisters_;
    InterruptLines interrupts_;
    Clock clock_;
    ClockedBus clockedBus_;  // what the CPU is connected to
    Cpu cpu_;
};
