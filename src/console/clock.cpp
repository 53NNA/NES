#include "src/console/clock.h"

Clock::Clock(Ppu& ppu, InterruptLines& interrupts) : ppu_(ppu), interrupts_(interrupts) {}

void Clock::beginCycle() {
    ppu_.tick();
    ppu_.tick();
    // The APU will run here too.
    cycles_++;
}

void Clock::endCycle() {
    ppu_.tick();
    bool wasPending = interrupts_.nmiPending();
    interrupts_.setNmi(ppu_.nmiRequested());
    nmiJustArrived_ = interrupts_.nmiPending() && !wasPending;
}

void Clock::runUntil(uint64_t cycle) {
    while (cycles_ < cycle) {
        beginCycle();
        endCycle();
    }
}

bool Clock::nmiJustArrived() const { return nmiJustArrived_; }

uint64_t Clock::cycles() const { return cycles_; }
