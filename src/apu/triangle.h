#pragma once

#include <cstdint>

#include "src/apu/length_counter.h"

// The triangle channel: a soft wave that goes up and down in steps, usually for
// the bass. It has no volume control.
class Triangle {
  public:
    // `number` is 0, 2 or 3, for $4008, $400A and $400B.
    void write(int number, uint8_t value);

    // Every CPU cycle.
    void tick();

    // For how many ticks will the output not change? skip() does that many at once.
    int quietTicks() const;
    void skip(int ticks);

    // The linear counter is a second, more precise way to stop the sound. It
    // counts about 240 times per second.
    void clockLinearCounter();
    void clockLength();

    int output() const;  // 0-15

    LengthCounter& length();
    const LengthCounter& length() const;

  private:
    bool playing() const;

    LengthCounter length_;

    bool control_ = false;  // keeps the linear counter at its start value
    int linearStart_ = 0;
    int linear_ = 0;
    bool reloadLinear_ = false;

    int step_ = 0;  // position in the wave, 0-31
    int period_ = 0;
    int timer_ = 0;
};
