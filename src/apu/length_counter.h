#pragma once

#include <cstdint>

// Stops a sound after a while. Used by every channel except the DMC.
//
// It counts down to 0, about 120 times per second, and the channel is silent
// at 0.
//
// setHalted() and load() take effect in applyWrites(), after the next clock().
// The chip is that slow too, and it matters to programs that write in exactly
// the cycle when it counts.
class LengthCounter {
  public:
    // From $4015. A channel that is switched off has length 0 and stays there.
    void setEnabled(bool enabled);

    // While halted it does not count, so the sound goes on.
    void setHalted(bool halted);

    // Starts a new sound. `index` (0-31) chooses one of the lengths in a table.
    void load(int index);

    void clock();

    // Call once per CPU cycle, after clock().
    void applyWrites();

    bool active() const { return count_ > 0; }

  private:
    bool enabled_ = false;
    bool halted_ = false;
    int count_ = 0;

    bool nextHalted_ = false;
    int nextCount_ = 0;  // 0 if there is no new sound
    bool justCounted_ = false;
};
