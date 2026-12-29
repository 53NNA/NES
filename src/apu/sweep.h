#pragma once

#include <cstdint>

// Slides the pitch of a pulse channel up or down, for sounds like a jump or a
// laser.
class Sweep {
  public:
    // The two pulse channels subtract slightly differently. The first one ends
    // up 1 lower, because its circuit leaves out the "+ 1" of a normal subtraction.
    explicit Sweep(bool isFirstPulse);

    // From $4001 or $4005:
    //   EPPP NSSS   E: enabled   P: how often   N: pitch goes up   S: step size
    void write(uint8_t value);

    // About 120 times per second. Returns the period to use from now on.
    int clock(int period);

    // Is the channel silent because its pitch is too high or would get too low?
    // This even counts while the sweep is switched off.
    bool mutes(int period) const;

  private:
    int target(int period) const;

    bool isFirstPulse_;
    bool enabled_ = false;
    bool subtract_ = false;
    int dividerPeriod_ = 0;
    int shift_ = 0;

    bool reload_ = false;
    int divider_ = 0;
};
