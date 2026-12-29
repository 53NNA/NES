#pragma once

#include "src/mapper/mapper.h"

// Mapper 1 (MMC1): switches the program, the tiles and the mirroring. Used by
// games such as The Legend of Zelda, Metroid and Mega Man 2.
//
// To save pins, the chip takes only one bit per write. A program writes 5 times,
// lowest bit first. The address of the fifth write chooses the register:
//
//   $8000-$9FFF  control     CPPMM   C: tile mode   P: program mode   M: mirroring
//   $A000-$BFFF  tiles at $0000
//   $C000-$DFFF  tiles at $1000
//   $E000-$FFFF  program bank
//
// Writing a value with bit 7 set starts over.
class Mmc1 : public Mapper {
  public:
    using Mapper::Mapper;  // the same constructor as Mapper

    Mirroring mirroring() const override;

  protected:
    size_t prgOffset(uint16_t address) const override;
    size_t chrOffset(uint16_t address) const override;
    size_t prgRamOffset(uint16_t address) const override;
    void writeRegister(uint16_t address, uint8_t value) override;

  private:
    // The 5 bits received so far, and how many there are.
    uint8_t shift_ = 0;
    int shiftCount_ = 0;

    // At the start the last program bank is at $C000, so that the program can
    // start from there.
    uint8_t control_ = 0x0C;
    uint8_t chrBank0_ = 0;
    uint8_t chrBank1_ = 0;
    uint8_t prgBank_ = 0;
};
