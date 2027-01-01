#pragma once

#include <cstdint>

// Where the PPU is in the picture.
//
// It works like the beam of an old TV: left to right, line by line. A line takes
// 341 steps, called dots, and a frame has 262 lines:
//
//   lines 0-239    the picture: dots 1-256 each draw one pixel
//   line  240      nothing happens
//   lines 241-260  vertical blank: programs prepare the next frame
//   line  261      the PPU gets ready to draw line 0
class PpuTiming {
  public:
    // Moves on by one dot. While the PPU is drawing, every second frame is one
    // dot shorter, which makes the colors look cleaner on a TV.
    void advance(bool drawing);

    // Moves on by several dots at once. It must not go past the last line, or past
    // the dot that may be left out.
    void skip(int dots);

    int scanline() const { return scanline_; }
    int dot() const { return dot_; }

    // How many frames have been completed.
    uint64_t frame() const;

    bool isAt(int scanline, int dot) const;

    // Lines 0-239
    bool isPictureLine() const;

    // Line 261
    bool isPreparationLine() const;

  private:
    void startNextFrame();

    int scanline_ = 0;
    int dot_ = 0;
    uint64_t frame_ = 0;
};
