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
    // Picks the sprites that touch `line`. Returns true if there were more than 8.
    bool prepareLine(int line, const SpriteMemory& sprites, SpriteSettings settings);

    // The first line from `line` on that has more than 8 sprites, or a line far below the
    // picture if there is none.
    int nextCrowdedLine(int line, const SpriteMemory& sprites, bool tall) const;

    // The left column of sprite zero if it was picked for the line, or -1.
    int leftOfSpriteZero() const { return count_ > 0 && line_[0].isSpriteZero ? line_[0].x : -1; }

    // For lines without sprites.
    void clear(SpriteSettings settings);

    // Fetches the pixels of the sprites, during dots 257-320. Like a tile of the
    // background, each one takes 8 dots. The PPU always fetches 8 sprites. For
    // places that are free, it fetches tile $FF and throws the result away.
    void fetch(int dot, PpuMemory& memory);

    // Does the work of the 8 dots for one sprite at once. `number` is 0-7.
    void fetchWhole(int number, const PpuMemory& memory);

    // Does fetching this sprite set bit 12 of the PPU's address?
    bool usesSecondTable(int number) const;

    SpritePixel pixel(int x) const;

    // Is there a sprite in the 8 columns that start at x?
    bool touches(int x) const;

  private:
    static constexpr int kMaxPerLine = 8;

    struct Sprite {
        uint16_t patternAddress;
        int x;
        uint8_t patternLow;  // the low bit of each of its 8 pixels on this line
        uint8_t patternHigh;
        uint8_t attributes;
        bool isSpriteZero;
    };

    std::array<Sprite, kMaxPerLine> line_{};
    int count_ = 0;

    // Which sprites touch each line. The chip looks at all 64 sprites for every line. We
    // do that only once, because most programs change them only between two pictures.
    struct LineList {
        uint8_t count;  // kMaxPerLine + 1 if there are too many
        std::array<uint8_t, kMaxPerLine> numbers;
    };
    static constexpr int kLines = 241;  // The chip also picks sprites for line 240.

    void updateLists(const SpriteMemory& sprites, bool tall) const;
    mutable std::array<LineList, kLines> lists_{};
    mutable uint32_t listsVersion_ = 0;  // of the sprite memory
    mutable bool listsTall_ = false;

    // Cache the first opaque sprite at each screen column for this line.
    void buildPixels() const;
    mutable bool pixelsReady_ = false;
    mutable std::array<SpritePixel, 256> pixels_{};
    mutable uint32_t touched_ = 0;  // one bit for each group of 8 columns
};
