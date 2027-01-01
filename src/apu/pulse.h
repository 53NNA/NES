#pragma once

#include <cstdint>

#include "src/apu/envelope.h"
#include "src/apu/length_counter.h"
#include "src/apu/sweep.h"

// A pulse channel: a wave that is either on or off. The NES has two, and they
// usually play the melody.
class Pulse {
  public:
    explicit Pulse(bool isFirstPulse);

    // `number` is 0-3, for $4000-$4003 or $4004-$4007.
    void write(int number, uint8_t value);

    // Every second CPU cycle.
    void tick();

    // For how many ticks will the output not change? skip() does that many at once.
    int quietTicks() const;
    void skip(int ticks);

    void clockEnvelope();
    void clockLengthAndSweep();

    int output() const;  // 0-15

    LengthCounter& length();
    const LengthCounter& length() const;

  private:
    // Is it silent, no matter where in the wave it is?
    bool silent() const;

    Envelope envelope_;
    Sweep sweep_;
    LengthCounter length_;

    int duty_ = 0;    // which wave shape
    int step_ = 0;    // position in the wave, 0-7
    int period_ = 0;  // how long each step takes; longer means a lower note
    int timer_ = 0;
};
