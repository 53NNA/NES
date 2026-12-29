#pragma once

#include <array>
#include <cstdint>

#include "src/ppu/ppu_memory.h"
#include "src/ppu/sprite_memory.h"

// What the sprites show at one pixel.
struct SpritePixel {
    uint8_t color = 0;  // palette in bits 3-2, color in bits 1-0; 0 if transparent
    bool behindBackground = false;
    bool isSpriteZero = false;  // the first sprite in sprite memory
};

// The program's choices in $2000 about sprites.
struct SpriteSettings {
    bool tall = false;          // 8x16 pixels instead of 8x8
    uint16_t patternTable = 0;  // $0000 or $1000; 8x16 sprites ignore it
};

// The sprites on one line of the picture. While the PPU draws a line, it already
// picks the sprites for the next one. It only has room for 8 of them.
class Sprites {
  public:
    // Picks the sprites that touch `line` and fetches their pixels. Returns true
    // if there were more than 8.
    bool prepareLine(int line, const SpriteMemory& sprites, const PpuMemory& memory,
                     SpriteSettings settings);

    // For lines without sprites.
    void clear();

    SpritePixel pixel(int x) const;

  private:
    static constexpr int kMaxPerLine = 8;

    struct Sprite {
        int x;
        uint8_t patternLow;  // the low bit of each of its 8 pixels on this line
        uint8_t patternHigh;
        uint8_t attributes;
        bool isSpriteZero;
    };

    std::array<Sprite, kMaxPerLine> line_{};
    int count_ = 0;
};
