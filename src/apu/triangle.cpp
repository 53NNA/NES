#include "src/apu/triangle.h"

namespace {

constexpr int kForever = 1 << 20;

}  // namespace

void Triangle::write(int number, uint8_t value) {
    switch (number) {
        case 0:
            control_ = (value & 0x80) != 0;
            length_.setHalted(control_);
            linearStart_ = value & 0x7F;
            break;
        case 2:
            period_ = (period_ & 0x700) | value;
            break;
        case 3:
            period_ = (period_ & 0x0FF) | (value & 0x07) << 8;
            length_.load(value >> 3);
            reloadLinear_ = true;
            break;
        default:
            break;  // $4009 does nothing.
    }
}

void Triangle::tick() {
    if (timer_ > 0) {
        timer_--;
        return;
    }
    timer_ = period_;
    // When it stops, the wave stays where it is instead of jumping to 0. That is
    // why this channel does not click.
    if (playing()) {
        step_ = (step_ + 1) % 32;
    }
}

bool Triangle::playing() const { return length_.active() && linear_ > 0; }

int Triangle::quietTicks() const { return playing() ? timer_ : kForever; }

void Triangle::skip(int ticks) {
    if (ticks <= timer_) {
        timer_ -= ticks;
    } else {
        ticks -= timer_ + 1;
        timer_ = period_ - ticks % (period_ + 1);
    }
}

void Triangle::clockLinearCounter() {
    if (reloadLinear_) {
        linear_ = linearStart_;
    } else if (linear_ > 0) {
        linear_--;
    }
    if (!control_) {
        reloadLinear_ = false;
    }
}

void Triangle::clockLength() { length_.clock(); }

int Triangle::output() const {
    return step_ < 16 ? 15 - step_ : step_ - 16;  // 15 down to 0, then 0 up to 15
}

LengthCounter& Triangle::length() { return length_; }

const LengthCounter& Triangle::length() const { return length_; }
