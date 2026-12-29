#pragma once

#include <cstdint>

#include "src/apu/apu.h"
#include "src/console/interrupt_lines.h"
#include "src/mapper/mapper.h"
#include "src/ppu/ppu.h"

// Counts CPU cycles and keeps the rest of the hardware in step with them.
//
// The PPU runs 3 times as fast as the CPU, so it does 3 dots in each CPU cycle.
// The APU runs at the speed of the CPU.
class Clock {
  public:
    Clock(Ppu& ppu, Apu& apu, Mapper& mapper, InterruptLines& interrupts);

    // The CPU uses the bus after 2 of the cycle's 3 dots, so call it between
    // these. At the end of the cycle the CPU looks at the interrupt lines.
    void beginCycle();
    void endCycle();

    // A whole cycle in which the CPU does not use the bus.
    void passCycle();

    // True if the interrupt arrived in the very last cycle. The CPU decides what to do
    // next just before the last cycle of an instruction, so that is too late: it
    // runs one more instruction first.
    bool nmiJustArrived() const;
    bool irqJustArrived() const;

    // All cycles since the console was switched on.
    uint64_t cycles() const;

  private:
    Ppu& ppu_;
    Apu& apu_;
    Mapper& mapper_;
    InterruptLines& interrupts_;
    uint64_t cycles_ = 0;
    bool nmiJustArrived_ = false;
    bool irqJustArrived_ = false;
};
