#include "src/apu/frame_counter.h"

namespace {

// When each step happens, in CPU cycles
constexpr int kStep1 = 7457;
constexpr int kStep2 = 14913;
constexpr int kStep3 = 22371;
constexpr int kStep4 = 29829;
constexpr int kStep5 = 37281;

}  // namespace

void FrameCounter::write(uint8_t value, bool oddCycle) {
    fiveSteps_ = (value & 0x80) != 0;
    irqDisabled_ = (value & 0x40) != 0;
    if (irqDisabled_) {
        irq_ = false;
    }
    restartDelay_ = oddCycle ? 4 : 3;
}

void FrameCounter::reset() {
    cycle_ = 0;
    restartDelay_ = 0;
    irq_ = false;
}

FrameClocks FrameCounter::tick() {
    FrameClocks clocks;
    cycle_++;
    if (restartDelay_ > 0) {
        restartDelay_--;
        if (restartDelay_ == 0) {
            cycle_ = 0;
            // With 5 steps, everything also happens once right away.
            clocks.quarter = fiveSteps_;
            clocks.half = fiveSteps_;
            return clocks;
        }
    }

    int lastStep = fiveSteps_ ? kStep5 : kStep4;
    clocks.half = cycle_ == kStep2 || cycle_ == lastStep;
    clocks.quarter = clocks.half || cycle_ == kStep1 || cycle_ == kStep3;

    // The interrupt is requested 3 cycles in a row, around the last step. A
    // program that clears it in the first two gets it again.
    if (!fiveSteps_ && !irqDisabled_ && cycle_ >= kStep4 - 1) {
        irq_ = true;
    }
    if (cycle_ == lastStep + 1) {
        cycle_ = 0;
    }
    return clocks;
}

bool FrameCounter::irqRequested() const { return irq_; }

void FrameCounter::clearIrq() { irq_ = false; }
