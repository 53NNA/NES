#pragma once

#include <cstdint>

#include "src/console/interrupt_lines.h"
#include "src/ppu/ppu.h"

// Counts CPU cycles and keeps the rest of the hardware in step with them.
//
// The PPU runs 3 times as fast as the CPU, so it does 3 dots in each CPU cycle.
class Clock {
  public:
    Clock(Ppu& ppu, InterruptLines& interrupts);

    // The CPU uses the bus after 2 of the cycle's 3 dots, so call it between
    // these. At the end of the cycle the CPU looks at the NMI line.
    void beginCycle();
    void endCycle();

    // Passes the time until `cycle`, for cycles in which the CPU does not use
    // the bus. Does nothing if that moment has already been reached.
    void runUntil(uint64_t cycle);

    // True if an NMI arrived in the very last cycle. The CPU decides what to do
    // next just before the last cycle of an instruction, so that is too late: it
    // runs one more instruction first.
    bool nmiJustArrived() const;

    // All cycles since the console was switched on.
    uint64_t cycles() const;

  private:
    Ppu& ppu_;
    InterruptLines& interrupts_;
    uint64_t cycles_ = 0;
    bool nmiJustArrived_ = false;
};
