#include "src/ppu/sprites.h"

namespace {

constexpr int kSpriteCount = 64;
constexpr uint8_t kEmptyTile = 0xFF;
constexpr int kFirstFetchDot = 257;

// Bits of the attribute byte
constexpr uint8_t kPalette = 0x03;
constexpr uint8_t kBehindBackground = 0x20;
constexpr uint8_t kFlipHorizontally = 0x40;
constexpr uint8_t kFlipVertically = 0x80;

// Where the pixels for one row of a sprite are.
uint16_t patternAddress(uint8_t tile, int row, SpriteSettings settings) {
    if (!settings.tall) {
        return settings.patternTable + tile * 16 + row;
    }
    // Tall sprites are two tiles, one above the other. The lowest bit of the tile
    // number chooses the pattern table instead.
    uint16_t table = (tile & 1) != 0 ? 0x1000 : 0x0000;
    int topTile = tile & 0xFE;
    int halfTile = row / 8;
    return table + (topTile + halfTile) * 16 + row % 8;
}

}  // namespace

bool Sprites::prepareLine(int line, const SpriteMemory& sprites, SpriteSettings settings) {
    clear(settings);
    int height = settings.tall ? 16 : 8;

    for (int i = 0; i < kSpriteCount; i++) {
        int top = sprites.at(i * 4) + 1;  // They appear one line lower than Y says.
        int row = line - top;
        if (row < 0 || row >= height) {
            continue;
        }
        if (count_ == kMaxPerLine) {
            return true;
        }

        uint8_t tile = sprites.at(i * 4 + 1);
        uint8_t attributes = sprites.at(i * 4 + 2);
        if ((attributes & kFlipVertically) != 0) {
            row = height - 1 - row;
        }

        Sprite& sprite = line_[count_];
        sprite.patternAddress = patternAddress(tile, row, settings);
        sprite.x = sprites.at(i * 4 + 3);
        sprite.attributes = attributes;
        sprite.isSpriteZero = i == 0;
        count_++;
    }
    return false;
}

void Sprites::clear(SpriteSettings settings) {
    count_ = 0;
    for (Sprite& sprite : line_) {
        sprite = Sprite{};
        sprite.patternAddress = patternAddress(kEmptyTile, 0, settings);
    }
}

void Sprites::fetch(int dot, PpuMemory& memory) {
    Sprite& sprite = line_[(dot - kFirstFetchDot) / 8];
    switch ((dot - kFirstFetchDot) % 8) {
        case 0:
            // The background's circuit still fetches two bytes that nobody needs.
            memory.setAddress(0x2000);
            break;
        case 4:
            sprite.patternLow = memory.fetch(sprite.patternAddress);
            break;
        case 6:
            sprite.patternHigh = memory.fetch(sprite.patternAddress + 8);
            break;
        default:
            break;  // Each fetch takes 2 dots.
    }
}

SpritePixel Sprites::pixel(int x) const {
    // If sprites overlap, the one that comes first in sprite memory wins.
    for (int i = 0; i < count_; i++) {
        const Sprite& sprite = line_[i];
        int column = x - sprite.x;
        if (column < 0 || column >= 8) {
            continue;
        }
        bool flipped = (sprite.attributes & kFlipHorizontally) != 0;
        int bit = flipped ? column : 7 - column;  // Bit 7 is the leftmost pixel.
        uint8_t color = ((sprite.patternLow >> bit) & 1) | (((sprite.patternHigh >> bit) & 1) << 1);
        if (color == 0) {
            continue;  // Transparent: look at the sprites underneath.
        }

        SpritePixel result;
        result.color = ((sprite.attributes & kPalette) << 2) | color;
        result.behindBackground = (sprite.attributes & kBehindBackground) != 0;
        result.isSpriteZero = sprite.isSpriteZero;
        return result;
    }
    return SpritePixel{};
}
