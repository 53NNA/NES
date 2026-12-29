#pragma once

#include <cstdint>

// The volume of a pulse or noise channel: either constant, or fading out from
// 15 to 0, like a plucked string.
class Envelope {
  public:
    // From $4000, $4004 or $400C:
    //   --LC VVVV   L: loop   C: constant volume
    //               V: the volume, or how slowly it fades
    void write(uint8_t value);

    // Starts fading from the top again, at the next clock.
    void restart();

    // About 240 times per second.
    void clock();

    int volume() const;  // 0-15

  private:
    bool loop_ = false;
    bool constant_ = false;
    int period_ = 0;  // also the constant volume

    bool restart_ = false;
    int divider_ = 0;
    int level_ = 0;
};
