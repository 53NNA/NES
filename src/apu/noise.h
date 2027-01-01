#pragma once

#include <cstdint>

#include "src/apu/envelope.h"
#include "src/apu/length_counter.h"

// The noise channel: random bits, for drums and explosions.
class Noise {
  public:
    // `number` is 0, 2 or 3, for $400C, $400E and $400F.
    void write(int number, uint8_t value);

    // Every CPU cycle.
    void tick();

    // For how many ticks will the output not change? skip() does that many at once.
    int quietTicks() const;
    void skip(int ticks);

    void clockEnvelope();
    void clockLength();

    int output() const;  // 0-15

    LengthCounter& length();
    const LengthCounter& length() const;

  private:
    bool silent() const;
    void makeNextBit();

    Envelope envelope_;
    LengthCounter length_;

    // Makes the "random" bits. Every step moves the 15 bits right, and the new bit
    // on the left comes from two of the others.
    uint16_t shift_ = 1;
    bool shortMode_ = false;  // repeats sooner, which sounds metallic
    int period_ = 4;
    int timer_ = 0;
};
