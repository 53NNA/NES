#include "src/console/clock.h"

#include <algorithm>

Clock::Clock(Ppu& ppu, Apu& apu, Mapper& mapper, InterruptLines& interrupts)
    : ppu_(ppu), apu_(apu), mapper_(mapper), interrupts_(interrupts) {}

void Clock::startBatching() {
    batching_ = true;
    nextEvent_ = 0;  // We do not know yet, so find out in the next cycle.
}

void Clock::stopBatching() {
    batching_ = false;
    statusSafeUntil_ = 0;
    spritesSafeUntil_ = 0;
    catchUp();
}

void Clock::beginCycle() {
    cycles_++;
    int cycles = static_cast<int>(cycles_ - hardwareCycles_);
    ppu_.run(3 * cycles - 1);
    apu_.run(cycles);
    hardwareCycles_ = cycles_;

    // The CPU may change something now, so these plans are not valid any more.
    statusSafeUntil_ = 0;
    spritesSafeUntil_ = 0;
}

void Clock::endCycle() {
    ppu_.run(1);
    checkInterrupts();
}

void Clock::planStatusReads() {
    // The CPU uses the bus after the second dot of a cycle, so the change must not happen
    // before the third one.
    if (batching_) {
        statusSafeUntil_ = cycles_ + ppu_.dotsUntilStatusChanges() / 3;
    }
}

void Clock::planSpriteWrites() {
    statusSafeUntil_ = 0;  // New sprites can change the status.
    if (batching_) {
        spritesSafeUntil_ = cycles_ + ppu_.dotsUntilSpriteMemoryIsUsed() / 3;
    }
}

void Clock::catchUp() {
    int cycles = static_cast<int>(cycles_ - hardwareCycles_);
    ppu_.run(3 * cycles);
    apu_.run(cycles);
    hardwareCycles_ = cycles_;
    checkInterrupts();
}

void Clock::checkInterrupts() {
    bool wasPending = interrupts_.nmiPending();
    interrupts_.setNmi(ppu_.nmiRequested());
    if (interrupts_.nmiPending() && !wasPending) {
        nmiArrival_ = cycles_;
    }

    bool wasRequested = interrupts_.irqRequested();
    interrupts_.sampleIrqs(apu_.frameIrqRequested(), apu_.dmcIrqRequested(),
                           mapper_.irqRequested());
    if (interrupts_.irqRequested() && !wasRequested) {
        irqArrival_ = cycles_;
    }

    if (batching_) {
        int ppuCycles = (ppu_.dotsUntilEvent() + 2) / 3;  // rounded up
        nextEvent_ = cycles_ + std::max(1, std::min(ppuCycles, apu_.cyclesUntilEvent()));
    } else {
        nextEvent_ = 0;
    }
}
