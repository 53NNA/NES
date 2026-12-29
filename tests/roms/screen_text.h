#pragma once

#include <string>

#include "src/console/console.h"

// Reads the text on the screen, one line per row of tiles.
//
// The test ROMs number their letter tiles like ASCII, so the nametable can be
// read as text. Other tiles become spaces.
inline std::string screenText(Console& console) {
    constexpr uint16_t kFirstNametable = 0x2000;
    std::string text;
    for (int row = 0; row < 30; row++) {
        std::string line;
        for (int column = 0; column < 32; column++) {
            uint8_t tile = console.ppu().memory().read(kFirstNametable + row * 32 + column);
            line += tile > ' ' && tile <= '~' ? static_cast<char>(tile) : ' ';
        }
        size_t end = line.find_last_not_of(' ');
        if (end != std::string::npos) {
            text += line.substr(0, end + 1) + "\n";
        }
    }
    return text;
}
