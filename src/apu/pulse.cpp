#include "src/apu/pulse.h"

namespace {

constexpr int kForever = 1 << 20;

// For how much of the time the wave is on: 1/8, 1/4, 1/2 or 3/4.
constexpr int kShapes[4][8] = {
    {0, 1, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 1, 0, 0, 0},
    {1, 0, 0, 1, 1, 1, 1, 1},
};

}  // namespace

Pulse::Pulse(bool isFirstPulse) : sweep_(isFirstPulse) {}

void Pulse::write(int number, uint8_t value) {
    switch (number) {
        case 0:
            duty_ = value >> 6;
            length_.setHalted((value & 0x20) != 0);
            envelope_.write(value);
            break;
        case 1:
            sweep_.write(value);
            break;
        case 2:
            period_ = (period_ & 0x700) | value;
            break;
        case 3:
            period_ = (period_ & 0x0FF) | (value & 0x07) << 8;
            length_.load(value >> 3);
            envelope_.restart();
            step_ = 0;
            break;
    }
}

void Pulse::tick() {
    if (timer_ > 0) {
        timer_--;
    } else {
        timer_ = period_;
        step_ = (step_ + 1) % 8;
    }
}

int Pulse::quietTicks() const { return silent() ? kForever : timer_; }

void Pulse::skip(int ticks) {
    if (ticks <= timer_) {
        timer_ -= ticks;
        return;
    }
    // The wave goes on, even if nobody can hear it.
    ticks -= timer_ + 1;
    step_ = (step_ + 1 + ticks / (period_ + 1)) % 8;
    timer_ = period_ - ticks % (period_ + 1);
}

void Pulse::clockEnvelope() { envelope_.clock(); }

void Pulse::clockLengthAndSweep() {
    length_.clock();
    period_ = sweep_.clock(period_);
}

int Pulse::output() const {
    return silent() || kShapes[duty_][step_] == 0 ? 0 : envelope_.volume();
}

bool Pulse::silent() const {
    return !length_.active() || envelope_.volume() == 0 || sweep_.mutes(period_);
}

LengthCounter& Pulse::length() { return length_; }

const LengthCounter& Pulse::length() const { return length_; }
