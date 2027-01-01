#pragma once

#include <cstdint>

// The PPU's position in the background. Programs set it through $2000, $2005
// and $2006, and the PPU itself moves it along while it draws.
//
// The position is an address in the nametables with extra bits on top:
//
//   yyy NN YYYYY XXXXX
//   |   |  |     +---- coarse X: tile column, 0-31
//   |   |  +---------- coarse Y: tile row, 0-31 (rows 30 and 31 are not tiles)
//   |   +------------- which of the 4 nametables
//   +----------------- fine Y: row of pixels inside the tile, 0-7
//
// Fine X (the column of pixels inside the tile) does not fit and is kept apart.
//
// There are two copies. Programs write to the "next" position, and the PPU
// draws with the "current" one. The PPU copies next to current at fixed moments:
// the horizontal part before every line, the vertical part before every frame.
//
// NESdev calls these registers v (current), t (next), x (fine X) and w (which
// write comes next).
class ScrollRegisters {
  public:
    // $2000: the lowest 2 bits choose the nametable.
    void writeControl(uint8_t value);

    // $2005: the first write is X, the second is Y, both in pixels.
    void writeScroll(uint8_t value);

    // $2006: the first write is the high byte, the second is the low byte. Only
    // the second one changes the current position.
    void writeAddress(uint8_t value);

    // Makes the next write to $2005 or $2006 count as the first.
    void resetWriteOrder();

    // The current position as an address in PPU memory, for $2007.
    uint16_t address() const;
    void addToAddress(uint16_t amount);

    // Where the PPU finds the current tile and its colors.
    uint16_t tileAddress() const;
    uint16_t attributeAddress() const;

    // One byte of colors covers 4x4 tiles, with 2 bits for each 2x2 block. This
    // is how far to shift the byte right to get the current tile's 2 bits.
    int attributeShift() const;

    int fineX() const { return fineX_; }
    int fineY() const { return current_ >> 12; }

    // Movements while drawing. Each wraps into the neighboring nametable.
    void moveRightOneTile();
    void moveDownOnePixel();

    void copyHorizontal();
    void copyVertical();

  private:
    uint16_t current_ = 0;
    uint16_t next_ = 0;
    uint8_t fineX_ = 0;
    bool secondWrite_ = false;
};
