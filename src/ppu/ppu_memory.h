#pragma once

#include <array>
#include <cstdint>

#include "src/mapper/mapper.h"

// What the graphics chip (PPU) sees on its own bus, which is separate from the
// CPU's:
//
//   $0000-$1FFF  pattern tables: the shapes of tiles, stored in the cartridge
//   $2000-$2FFF  4 nametables: which tile goes where on each background screen
//   $3000-$3EFF  the nametables again
//   $3F00-$3F1F  palettes: 4 for the background, then 4 for sprites
//   $3F20-$3FFF  the palettes again, over and over
//
// The PPU has room for 4 nametables but the console only has memory for 2. The
// cartridge decides which ones share memory (see Mirroring).
class PpuMemory {
  public:
    // The mapper must outlive this object.
    explicit PpuMemory(Mapper& mapper);

    // Only the lowest 14 bits of an address count, as on the real chip.
    // read() has no side effects.
    uint8_t read(uint16_t address) const;
    void write(uint16_t address, uint8_t value);

    // Puts an address on the PPU's bus. The cartridge can see it, and some mappers
    // use that to find out how far the picture has been drawn.
    void setAddress(uint16_t address);

    // Bit 12 of the last address.
    bool a12() const { return (address_ & 0x1000) != 0; }

    // What the PPU does while drawing: both of the above.
    uint8_t fetch(uint16_t address);

    // combinePixels returns a resolved index (0 or a nontransparent color).
    // None of the mirrored entries $10, $14, $18, $1C are possible here.
    uint8_t pixelColor(uint8_t index) const { return palettes_[index]; }

  private:
    size_t nametableIndex(uint16_t address) const;

    Mapper& mapper_;
    uint16_t address_ = 0;
    // 4 KB is enough for four-screen cartridges, which add 2 KB of their own.
    std::array<uint8_t, 4096> nametables_{};
    std::array<uint8_t, 32> palettes_{};
};
