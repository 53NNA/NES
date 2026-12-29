#include "src/apu/envelope.h"

namespace {

constexpr int kLoudest = 15;

}  // namespace

void Envelope::write(uint8_t value) {
    loop_ = (value & 0x20) != 0;
    constant_ = (value & 0x10) != 0;
    period_ = value & 0x0F;
}

void Envelope::restart() { restart_ = true; }

void Envelope::clock() {
    if (restart_) {
        restart_ = false;
        level_ = kLoudest;
        divider_ = period_;
        return;
    }
    if (divider_ > 0) {
        divider_--;
        return;
    }
    divider_ = period_;
    if (level_ > 0) {
        level_--;
    } else if (loop_) {
        level_ = kLoudest;
    }
}

int Envelope::volume() const { return constant_ ? period_ : level_; }
