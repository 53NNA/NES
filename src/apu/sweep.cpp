#include "src/apu/sweep.h"

namespace {

constexpr int kShortestPeriod = 8;
constexpr int kLongestPeriod = 0x7FF;

}  // namespace

Sweep::Sweep(bool isFirstPulse) : isFirstPulse_(isFirstPulse) {}

void Sweep::write(uint8_t value) {
    enabled_ = (value & 0x80) != 0;
    dividerPeriod_ = (value >> 4) & 0x07;
    subtract_ = (value & 0x08) != 0;
    shift_ = value & 0x07;
    reload_ = true;
}

int Sweep::clock(int period) {
    // With a step size of 0 nothing changes, not even when adding.
    if (divider_ == 0 && enabled_ && shift_ > 0 && !mutes(period)) {
        period = target(period);
    }
    if (divider_ == 0 || reload_) {
        divider_ = dividerPeriod_;
        reload_ = false;
    } else {
        divider_--;
    }
    return period;
}

bool Sweep::mutes(int period) const {
    return period < kShortestPeriod || target(period) > kLongestPeriod;
}

int Sweep::target(int period) const {
    int change = period >> shift_;
    if (!subtract_) {
        return period + change;
    }
    int result = period - change - (isFirstPulse_ ? 1 : 0);
    return result < 0 ? 0 : result;
}
