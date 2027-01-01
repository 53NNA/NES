#pragma once

#include <array>

#include "src/mapper/mapper.h"

// Mapper 4 (MMC3): switches the program and the tiles in small pieces, and can
// interrupt the CPU at a chosen line of the picture. Used by games such as Super
// Mario Bros. 3, Kirby's Adventure and Mega Man 3-6.
//
//   $8000 even  choose one of 8 bank registers, and how the pieces are arranged
//   $8001 odd   the value for that register
//   $A000 even  mirroring
//   $A001 odd   protects PRG RAM (we ignore it, because no game needs it)
//   $C000 even  how many lines to count
//   $C001 odd   start counting again at the next line
//   $E000 even  switch interrupts off, and end the current one
//   $E001 odd   switch interrupts on
//
// Each register also answers at every other even or odd address in its 8 KB.
//
// The chip does not know about lines. It watches bit 12 of the PPU's address
// (called A12), which tells the two pattern tables apart. Usually the background
// is in the first table and the sprites are in the second, so the bit changes
// from 0 to 1 once per line, when the PPU starts to fetch sprites.
class Mmc3 : public Mapper {
  public:
    using Mapper::Mapper;  // the same constructor as Mapper

    Mirroring mirroring() const override;
    void ppuAddressChanged(uint16_t address) override;
    void cpuCyclesPassed(int count) override;
    bool irqRequested() const override;
    bool watchesA12() const override;
    bool mayInterruptSoon() const override;

  protected:
    size_t prgOffset(uint16_t address) const override;
    size_t chrOffset(uint16_t address) const override;
    void writeRegister(uint16_t address, uint8_t value) override;

  private:
    void countLine();

    // Registers 0-5 are for tiles, 6 and 7 for the program.
    std::array<uint8_t, 8> banks_{0, 2, 4, 5, 6, 7, 0, 1};
    uint8_t bankSelect_ = 0;
    bool horizontalMirroring_ = false;

    uint8_t linesToCount_ = 0;
    uint8_t linesLeft_ = 0;
    bool restart_ = false;
    bool irqEnabled_ = false;
    bool irq_ = false;

    bool a12_ = false;
    int cyclesLow_ = 0;  // for how many CPU cycles A12 has been 0
};
