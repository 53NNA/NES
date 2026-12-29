#include "src/apu/noise.h"

namespace {

// In CPU cycles
constexpr int kPeriods[16] = {4,   8,   16,  32,  64,  96,   128,  160,
                              202, 254, 380, 508, 762, 1016, 2034, 4068};

}  // namespace

void Noise::write(int number, uint8_t value) {
    switch (number) {
        case 0:
            length_.setHalted((value & 0x20) != 0);
            envelope_.write(value);
            break;
        case 2:
            shortMode_ = (value & 0x80) != 0;
            period_ = kPeriods[value & 0x0F];
            break;
        case 3:
            length_.load(value >> 3);
            envelope_.restart();
            break;
        default:
            break;  // $400D does nothing.
    }
}

void Noise::tick() {
    if (timer_ > 0) {
        timer_--;
        return;
    }
    timer_ = period_ - 1;
    int otherBit = shortMode_ ? 6 : 1;
    int newBit = (shift_ ^ (shift_ >> otherBit)) & 1;
    shift_ = (shift_ >> 1) | (newBit << 14);
}

void Noise::clockEnvelope() { envelope_.clock(); }

void Noise::clockLength() { length_.clock(); }

int Noise::output() const {
    bool silent = !length_.active() || (shift_ & 1) != 0;
    return silent ? 0 : envelope_.volume();
}

LengthCounter& Noise::length() { return length_; }

const LengthCounter& Noise::length() const { return length_; }
