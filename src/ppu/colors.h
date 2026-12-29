#pragma once

#include <cstdint>

struct Rgb {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

// Turns one of the NES's 64 color numbers into a color for a modern screen.
//
// There is no exact answer. The PPU made a TV signal directly, without red,
// green and blue, and every TV showed it a little differently.
Rgb toRgb(uint8_t color);
