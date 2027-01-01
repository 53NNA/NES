#include "src/ppu/background.h"

#include <array>

void Background::shift() { pixels_ <<= 4; }

void Background::fetch(int dot, PpuMemory& memory, const ScrollRegisters& scroll,
                       uint16_t patternTable) {
    // Each tile takes 16 bytes: 8 rows of low bits, then 8 rows of high bits.
    uint16_t pattern = patternTable + tile_ * 16 + scroll.fineY();

    switch ((dot - 1) % 8) {
        case 0:
            loadShiftRegisters();  // The tile before this one is complete.
            tile_ = memory.fetch(scroll.tileAddress());
            break;
        case 2:
            palette_ = (memory.fetch(scroll.attributeAddress()) >> scroll.attributeShift()) & 0x03;
            break;
        case 4:
            patternLow_ = memory.fetch(pattern);
            break;
        case 6:
            patternHigh_ = memory.fetch(pattern + 8);
            break;
        default:
            break;  // Each fetch takes 2 dots.
    }
}

void Background::loadShiftRegisters() {
    // Each bit of a pattern byte belongs to a different pixel. Spread the bits
    // four places apart so the two planes can be combined eight pixels at once.
    static constexpr auto spread = [] {
        std::array<uint32_t, 256> table{};
        for (unsigned byte = 0; byte < table.size(); ++byte) {
            for (int bit = 0; bit < 8; ++bit) {
                table[byte] |= ((byte >> bit) & 1u) << (4 * bit);
            }
        }
        return table;
    }();
    uint32_t colors = spread[patternLow_] | (spread[patternHigh_] << 1);
    // A zero color is transparent, regardless of palette.
    uint32_t opaque = spread[patternLow_ | patternHigh_];
    uint32_t next = colors | (opaque * (palette_ << 2));
    pixels_ = (pixels_ & 0xffffffff00000000ULL) | next;
}

uint32_t Background::fetchWholeTile(const PpuMemory& memory, const ScrollRegisters& scroll,
                                    uint16_t patternTable) {
    loadShiftRegisters();  // The tile before this one is complete.
    uint32_t visible = (pixels_ << (4 * scroll.fineX())) >> 32;

    tile_ = memory.read(scroll.tileAddress());
    palette_ = (memory.read(scroll.attributeAddress()) >> scroll.attributeShift()) & 0x03;
    uint16_t pattern = patternTable + tile_ * 16 + scroll.fineY();
    patternLow_ = memory.read(pattern);
    patternHigh_ = memory.read(pattern + 8);

    pixels_ <<= 7 * 4;
    return visible;
}

uint8_t Background::pixel(int fineX) const { return (pixels_ >> (60 - fineX * 4)) & 0x0F; }
