#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "src/cartridge/cartridge.h"
#include "src/console/interrupt_lines.h"
#include "src/cpu/cpu.h"
#include "src/io/controller.h"
#include "src/io/io_registers.h"
#include "src/io/oam_dma.h"
#include "src/mapper/mapper.h"
#include "src/memory/nes_bus.h"
#include "src/ppu/mock_ppu.h"

// A whole NES with a cartridge in it, switched on and ready to run.
//
// This class owns the hardware, connects it, and decides whose turn it is. How
// each part works is up to that part. To play another game, make a new Console.
class Console {
  public:
    // Loads a .nes file. Throws CartridgeError if we cannot run it.
    explicit Console(const std::string& romPath);

    explicit Console(Cartridge cartridge);

    // The parts point at each other, so a copy would be wired to the original.
    Console(const Console&) = delete;
    Console& operator=(const Console&) = delete;

    // Presses the reset button. RAM keeps its contents, as on a real NES.
    void reset();

    // Does the next thing the CPU has to do: either start an interrupt handler
    // or run one instruction, plus the DMA it may have asked for. Returns how
    // many CPU cycles that took.
    int step();

    // All CPU cycles since the console was switched on.
    uint64_t cpuCycles() const;

    // Press and release buttons here.
    Controller& controller1();
    Controller& controller2();

    // Direct access to the parts, for tests and debugging tools. Reading from
    // the bus can have side effects, just as it does for the CPU.
    Cpu& cpu();
    NesBus& bus();
    MockPpu& ppu();
    InterruptLines& interrupts();

  private:
    // Returns the cycles used, or 0 if there was no interrupt to handle.
    int handleInterrupt();

    // Every cycle that passes goes through here.
    void advance(int cycles);

    std::unique_ptr<Mapper> mapper_;
    NesBus bus_;
    MockPpu ppu_;  // to be replaced by a real PPU
    OamDma oamDma_;
    Controller controller1_;
    Controller controller2_;
    IoRegisters ioRegisters_;
    InterruptLines interrupts_;
    Cpu cpu_;
    uint64_t cpuCycles_ = 0;
};
