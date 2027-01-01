#include "src/ppu/sprites.h"

#include <algorithm>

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
    updateLists(sprites, settings.tall);
    const LineList& list = lists_[line];
    int height = settings.tall ? 16 : 8;

    count_ = std::min<int>(list.count, kMaxPerLine);
    for (int i = 0; i < count_; i++) {
        int number = list.numbers[i];
        int row = line - (sprites.at(number * 4) + 1);
        uint8_t tile = sprites.at(number * 4 + 1);
        uint8_t attributes = sprites.at(number * 4 + 2);
        if ((attributes & kFlipVertically) != 0) {
            row = height - 1 - row;
        }

        Sprite& sprite = line_[i];
        sprite.patternAddress = patternAddress(tile, row, settings);
        sprite.x = sprites.at(number * 4 + 3);
        sprite.attributes = attributes;
        sprite.isSpriteZero = number == 0;
    }
    return list.count > kMaxPerLine;
}

void Sprites::updateLists(const SpriteMemory& sprites, bool tall) const {
    if (listsVersion_ == sprites.version() && listsTall_ == tall) {
        return;
    }
    listsVersion_ = sprites.version();
    listsTall_ = tall;
    for (LineList& list : lists_) {
        list.count = 0;
    }
    for (int i = 0; i < kSpriteCount; i++) {
        int top = sprites.at(i * 4) + 1;  // They appear one line lower than Y says.
        int bottom = std::min(top + (tall ? 16 : 8), kLines);
        for (int line = top; line < bottom; line++) {
            LineList& list = lists_[line];
            if (list.count < kMaxPerLine) {
                list.numbers[list.count] = i;
                list.count++;
            } else {
                list.count = kMaxPerLine + 1;
            }
        }
    }
}

int Sprites::nextCrowdedLine(int line, const SpriteMemory& sprites, bool tall) const {
    updateLists(sprites, tall);
    while (line < kLines && lists_[line].count <= kMaxPerLine) {
        line++;
    }
    return line < kLines ? line : 2 * kLines;
}

void Sprites::clear(SpriteSettings settings) {
    pixelsReady_ = false;
    count_ = 0;
    for (Sprite& sprite : line_) {
        sprite = Sprite{};
        sprite.patternAddress = patternAddress(kEmptyTile, 0, settings);
    }
}

void Sprites::fetch(int dot, PpuMemory& memory) {
    pixelsReady_ = false;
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

void Sprites::fetchWhole(int number, const PpuMemory& memory) {
    pixelsReady_ = false;
    Sprite& sprite = line_[number];
    sprite.patternLow = memory.read(sprite.patternAddress);
    sprite.patternHigh = memory.read(sprite.patternAddress + 8);
}

bool Sprites::usesSecondTable(int number) const {
    return (line_[number].patternAddress & 0x1000) != 0;
}

void Sprites::buildPixels() const {
    pixels_.fill(SpritePixel{});
    touched_ = 0;
    // Fetches can stop partway through a line if rendering is turned off.
    // Decode only when the line is needed, from the bytes actually fetched.
    for (int i = 0; i < count_; ++i) {
        const Sprite& sprite = line_[i];
        bool flipped = (sprite.attributes & kFlipHorizontally) != 0;
        touched_ |= 1u << (sprite.x / 8);
        touched_ |= 1u << (std::min(sprite.x + 7, 255) / 8);
        for (int column = 0; column < 8 && sprite.x + column < 256; ++column) {
            int bit = flipped ? column : 7 - column;
            uint8_t color =
                ((sprite.patternLow >> bit) & 1) | (((sprite.patternHigh >> bit) & 1) << 1);
            SpritePixel& result = pixels_[sprite.x + column];
            if (color == 0 || result.color != 0) continue;  // First opaque pixel wins.
            result.color = ((sprite.attributes & kPalette) << 2) | color;
            result.behindBackground = (sprite.attributes & kBehindBackground) != 0;
            result.isSpriteZero = sprite.isSpriteZero;
        }
    }
    pixelsReady_ = true;
}

SpritePixel Sprites::pixel(int x) const {
    if (count_ == 0 || x < 0 || x >= 256) return SpritePixel{};
    if (!pixelsReady_) buildPixels();
    return pixels_[x];
}

bool Sprites::touches(int x) const {
    if (count_ == 0) return false;
    if (!pixelsReady_) buildPixels();
    return ((touched_ >> (x / 8)) & 1) != 0;
}
