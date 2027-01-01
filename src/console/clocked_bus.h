#pragma once

#include "src/apu/dmc.h"
#include "src/console/clock.h"
#include "src/memory/bus.h"
#include "src/memory/nes_bus.h"

// Sits between the CPU and the real bus, and lets one cycle pass for each byte
// that is read or written.
//
// Our CPU runs a whole instruction in one go. Without this, the PPU would only
// catch up afterwards, and a program that reads the PPU's status would always
// see how it was before the instruction started.
//
// It also reads the bytes that the DMC needs for recorded sounds. The CPU has to
// wait meanwhile, because only one of them can use the bus.
class ClockedBus final : public Bus {
  public:
    ClockedBus(Bus& bus, Clock& clock, Dmc& dmc);

    // With a real NES bus it can be faster, because the compiler knows what is there.
    ClockedBus(NesBus& bus, Clock& clock, Dmc& dmc);

    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

    // Passes cycles in which the CPU does not need the bus.
    void idle(int cycles);

    // For how many cycles the CPU has had to wait for the DMC, in total.
    uint64_t waitedCycles() const { return waitedCycles_; }

  private:
    void serveDmc() {
        if (dmc_.needsByte()) {
            giveByteToDmc();
        }
    }
    void giveByteToDmc();

    Bus& bus_;
    NesBus* nesBus_ = nullptr;  // the same bus, if it is one
    Clock& clock_;
    Dmc& dmc_;
    uint64_t waitedCycles_ = 0;
};
