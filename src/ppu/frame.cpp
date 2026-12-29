#include "src/ppu/frame.h"

uint8_t Frame::at(int x, int y) const { return pixels_[y * kFrameWidth + x]; }

void Frame::set(int x, int y, uint8_t color) { pixels_[y * kFrameWidth + x] = color; }
