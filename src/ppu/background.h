#pragma once

#include <cstdint>

#include "src/ppu/ppu_memory.h"
#include "src/ppu/scroll_registers.h"

// Produces the background, one pixel at a time.
//
// The background is made of tiles of 8x8 pixels. For each tile the PPU needs 4
// bytes, and it takes 8 dots to fetch them, 2 for each:
//
//   1. the tile number, from the nametable
//   2. the colors, from the attribute table
//   3. the low bit of each of the 8 pixels, from the pattern table
//   4. the high bit of each of the 8 pixels
//
// Meanwhile it draws the tile it fetched before. The pixels wait in shift
// registers, 16 bits wide: the 8 being drawn, and the next 8 behind them. That
// is what makes it possible to scroll by single pixels.
class Background {
  public:
    // Moves on to the next pixel.
    void shift();

    // Does the part of fetching a tile that belongs to this dot. `patternTable`
    // is $0000 or $1000.
    void fetch(int dot, PpuMemory& memory, const ScrollRegisters& scroll, uint16_t patternTable);

    // Does the work of 8 dots at once: shows the 8 pixels that come next, fetches a
    // whole tile, and moves on by 7 pixels. Each group of four bits in the result is
    // one pixel like the ones from pixel(), with the leftmost in the highest bits.
    uint32_t fetchWholeTile(const PpuMemory& memory, const ScrollRegisters& scroll,
                            uint16_t patternTable);

    // The current pixel: which palette in bits 3-2, and which of its colors in
    // bits 1-0. Returns 0 if it is transparent. `fineX` is 0-7.
    uint8_t pixel(int fineX) const;

  private:
    void loadShiftRegisters();

    // The tile being fetched
    uint8_t tile_ = 0;
    uint8_t palette_ = 0;
    uint8_t patternLow_ = 0;
    uint8_t patternHigh_ = 0;

    // The same 16 pixels as four parallel shift registers, stored together.
    // Each group of four bits holds one pixel (ppcc). Leftmost pixel first.
    uint64_t pixels_ = 0;
};
