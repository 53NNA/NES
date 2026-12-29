#include "src/ppu/open_bus.h"

namespace {

// About 0.6 seconds. It varies between consoles and with temperature.
constexpr int kFramesUntilFaded = 36;

}  // namespace

uint8_t OpenBus::value() const { return value_; }

void OpenBus::drive(uint8_t value, uint8_t mask) {
    value_ = (value_ & ~mask) | (value & mask);
    for (int bit = 0; bit < 8; bit++) {
        if ((mask & (1 << bit)) != 0) {
            framesLeft_[bit] = kFramesUntilFaded;
        }
    }
}

void OpenBus::endFrame() {
    for (int bit = 0; bit < 8; bit++) {
        if (framesLeft_[bit] == 0) {
            value_ &= ~(1 << bit);
        } else {
            framesLeft_[bit]--;
        }
    }
}
