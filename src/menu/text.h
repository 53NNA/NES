#pragma once

#include <cstdint>
#include <string>

#include "src/ppu/frame.h"

// Each letter takes a square of 8x8 pixels, like the tiles in NES games.
constexpr int kLetterSize = 8;

// Draws one line of text into a picture. x and y are the top left corner, in
// pixels, and `color` is one of the NES's 64 color numbers. Parts outside the
// picture are left out.
//
// There are only capitals, digits and some punctuation. Small letters are drawn
// as capitals, and anything we have no picture of as a question mark.
//
// `scale` makes the letters larger: 2 is twice as wide and twice as high.
void drawText(Frame& frame, int x, int y, const std::string& text, uint8_t color, int scale = 1);
