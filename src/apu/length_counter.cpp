#include "src/apu/length_counter.h"

namespace {

// Even entries are note lengths at two tempos, odd entries mostly rise by 2.
constexpr int kLengths[32] = {
    10, 254, 20, 2,  40, 4,  80, 6,  160, 8,  60, 10, 14, 12, 26, 14,  //
    12, 16,  24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30,
};

}  // namespace

void LengthCounter::setEnabled(bool enabled) {
    enabled_ = enabled;
    if (!enabled) {
        count_ = 0;
        nextCount_ = 0;
    }
}

void LengthCounter::setHalted(bool halted) { nextHalted_ = halted; }

void LengthCounter::load(int index) {
    if (enabled_) {
        nextCount_ = kLengths[index];
    }
}

void LengthCounter::clock() {
    if (count_ > 0 && !halted_) {
        count_--;
        justCounted_ = true;
    }
}

void LengthCounter::applyWrites() {
    halted_ = nextHalted_;
    // If it counted down in this same cycle, the chip ignores the new length.
    if (nextCount_ > 0 && !justCounted_) {
        count_ = nextCount_;
    }
    nextCount_ = 0;
    justCounted_ = false;
}

bool LengthCounter::active() const { return count_ > 0; }
