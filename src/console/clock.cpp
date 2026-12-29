#include "src/console/clock.h"

Clock::Clock(Ppu& ppu, Apu& apu, Mapper& mapper, InterruptLines& interrupts)
    : ppu_(ppu), apu_(apu), mapper_(mapper), interrupts_(interrupts) {}

void Clock::beginCycle() {
    ppu_.tick();
    ppu_.tick();
    apu_.tick();
    mapper_.cpuCyclePassed();
    cycles_++;
}

void Clock::endCycle() {
    ppu_.tick();

    bool wasPending = interrupts_.nmiPending();
    interrupts_.setNmi(ppu_.nmiRequested());
    nmiJustArrived_ = interrupts_.nmiPending() && !wasPending;

    bool wasRequested = interrupts_.irqRequested();
    interrupts_.setIrq(IrqSource::ApuFrameCounter, apu_.frameIrqRequested());
    interrupts_.setIrq(IrqSource::ApuSamples, apu_.dmcIrqRequested());
    interrupts_.setIrq(IrqSource::Mapper, mapper_.irqRequested());
    irqJustArrived_ = interrupts_.irqRequested() && !wasRequested;
}

void Clock::passCycle() {
    beginCycle();
    endCycle();
}

bool Clock::nmiJustArrived() const { return nmiJustArrived_; }

bool Clock::irqJustArrived() const { return irqJustArrived_; }

uint64_t Clock::cycles() const { return cycles_; }
