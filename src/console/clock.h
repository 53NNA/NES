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
//
// Normally the other hardware runs in every cycle. While batching is on, it falls
// behind and catches up later with many cycles at once, which is much faster. Nobody
// can tell the difference, because it always catches up:
//
//   - before the CPU uses one of its registers (see ClockedBus)
//   - when it could interrupt the CPU, finish a picture or need something
class Clock {
  public:
    Clock(Ppu& ppu, Apu& apu, Mapper& mapper, InterruptLines& interrupts);

    void startBatching();
    void stopBatching();  // also catches up

    // The CPU uses the bus after 2 of the cycle's 3 dots, so call it between
    // these. At the end of the cycle the CPU looks at the interrupt lines.
    void beginCycle();
    void endCycle();

    // A whole cycle in which the CPU does not use the bus, or only uses memory that no
    // other hardware looks at.
    void passCycle() {
        cycles_++;
        if (cycles_ >= nextEvent_) {
            catchUp();
        }
    }

    // May the CPU read the PPU's status, or write to its sprite memory, in the next cycle
    // although the PPU has not caught up? Programs do these two things so often that it
    // is worth finding out. Call the plan functions after the PPU has caught up.
    bool canReadStatusEarly() const { return cycles_ < statusSafeUntil_; }
    bool canWriteSpritesEarly() const { return cycles_ < spritesSafeUntil_; }
    // Using the bus normally ends both plans, so only one of them is ever active.
    void planStatusReads();
    void planSpriteWrites();

    // True if the interrupt arrived in the very last cycle. The CPU decides what to do
    // next just before the last cycle of an instruction, so that is too late: it
    // runs one more instruction first.
    bool nmiJustArrived() const { return nmiArrival_ == cycles_; }
    bool irqJustArrived() const { return irqArrival_ == cycles_; }

    // All cycles since the console was switched on.
    uint64_t cycles() const { return cycles_; }

  private:
    void catchUp();
    void checkInterrupts();

    Ppu& ppu_;
    Apu& apu_;
    Mapper& mapper_;
    InterruptLines& interrupts_;

    uint64_t cycles_ = 0;
    uint64_t hardwareCycles_ = 0;  // how far the other hardware has come
    uint64_t nextEvent_ = 0;       // when it has to catch up at the latest
    uint64_t statusSafeUntil_ = 0;
    uint64_t spritesSafeUntil_ = 0;
    bool batching_ = false;

    // The cycles in which the last interrupts arrived. At the start, there were none.
    uint64_t nmiArrival_ = UINT64_MAX;
    uint64_t irqArrival_ = UINT64_MAX;
};
