#pragma once

#include <array>
#include <cstdint>

constexpr int kFrameWidth = 256;
constexpr int kFrameHeight = 240;

// One finished picture. Each pixel is one of the NES's 64 color numbers.
class Frame {
  public:
    uint8_t at(int x, int y) const { return pixels_[y * kFrameWidth + x]; }
    void set(int x, int y, uint8_t color) { pixels_[y * kFrameWidth + x] = color; }

    // The pixels of one line, from left to right.
    uint8_t* line(int y) { return &pixels_[y * kFrameWidth]; }

  private:
    std::array<uint8_t, kFrameWidth * kFrameHeight> pixels_{};
};
