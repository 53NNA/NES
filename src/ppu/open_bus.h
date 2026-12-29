#pragma once

#include <array>
#include <cstdint>

// The value left on the wires between the CPU and the PPU.
//
// Some registers cannot be read, and others only drive some of their 8 bits. The
// program then sees whatever was there before. Each bit fades to 0 if it is not
// refreshed for a while, because the wires slowly lose their charge.
class OpenBus {
  public:
    uint8_t value() const;

    // Drives the bits in `mask` with those of `value`. The others keep fading.
    void drive(uint8_t value, uint8_t mask);

    // Call once per frame, so the bits can fade.
    void endFrame();

  private:
    uint8_t value_ = 0;
    std::array<int, 8> framesLeft_{};  // one for each bit
};
