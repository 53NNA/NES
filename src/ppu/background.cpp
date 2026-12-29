#include "src/ppu/background.h"

void Background::shift() {
    shiftPatternLow_ <<= 1;
    shiftPatternHigh_ <<= 1;
    shiftPaletteLow_ <<= 1;
    shiftPaletteHigh_ <<= 1;
}

void Background::fetch(int dot, const PpuMemory& memory, const ScrollRegisters& scroll,
                       uint16_t patternTable) {
    // Each tile takes 16 bytes: 8 rows of low bits, then 8 rows of high bits.
    uint16_t pattern = patternTable + tile_ * 16 + scroll.fineY();

    switch ((dot - 1) % 8) {
        case 0:
            loadShiftRegisters();  // The tile before this one is complete.
            tile_ = memory.read(scroll.tileAddress());
            break;
        case 2:
            palette_ = (memory.read(scroll.attributeAddress()) >> scroll.attributeShift()) & 0x03;
            break;
        case 4:
            patternLow_ = memory.read(pattern);
            break;
        case 6:
            patternHigh_ = memory.read(pattern + 8);
            break;
        default:
            break;  // Each fetch takes 2 dots.
    }
}

void Background::loadShiftRegisters() {
    shiftPatternLow_ = (shiftPatternLow_ & 0xFF00) | patternLow_;
    shiftPatternHigh_ = (shiftPatternHigh_ & 0xFF00) | patternHigh_;
    // The whole tile uses the same palette, so repeat its bits 8 times.
    shiftPaletteLow_ = (shiftPaletteLow_ & 0xFF00) | ((palette_ & 1) != 0 ? 0xFF : 0x00);
    shiftPaletteHigh_ = (shiftPaletteHigh_ & 0xFF00) | ((palette_ & 2) != 0 ? 0xFF : 0x00);
}

uint8_t Background::pixel(int fineX) const {
    int bit = 15 - fineX;
    uint8_t color = ((shiftPatternLow_ >> bit) & 1) | (((shiftPatternHigh_ >> bit) & 1) << 1);
    if (color == 0) {
        return 0;
    }
    uint8_t palette = ((shiftPaletteLow_ >> bit) & 1) | (((shiftPaletteHigh_ >> bit) & 1) << 1);
    return (palette << 2) | color;
}
