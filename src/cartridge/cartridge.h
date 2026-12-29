#pragma once

#include <cstdint>
#include <vector>

// How the cartridge arranges the graphics chip's background screens. There is
// room for 4 screens but only memory for 2, so each one appears twice.
enum class Mirroring {
    Horizontal,  // left and right are the same: suits games that scroll vertically
    Vertical,    // top and bottom are the same: suits games that scroll horizontally
    FourScreen,  // the cartridge adds memory, so all 4 are different (rare)

    // All 4 are the same. Some mappers can switch between the two screens.
    FirstScreen,
    SecondScreen,
};

// What is inside a game cartridge, whatever file format it came from.
//
// This is only data. It does not know about the CPU or the graphics chip.
struct Cartridge {
    std::vector<uint8_t> prgRom;  // the program, read by the CPU

    // The graphics tiles. Some cartridges have no graphics ROM. They have RAM
    // instead, which starts as zeros and is filled in by the program.
    std::vector<uint8_t> chr;
    bool chrIsRam = false;

    // Extra memory for the program. With a battery it keeps its contents when
    // the power is off, which is how games save progress.
    std::vector<uint8_t> prgRam;
    bool hasBattery = false;

    int mapperId = 0;  // which bank-switching circuit the cartridge uses
    Mirroring mirroring = Mirroring::Horizontal;
};
