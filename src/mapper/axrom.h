#pragma once

#include "src/mapper/mapper.h"

// Mapper 7: switches the whole program at once, and shows one of two background
// screens. Used by games such as Battletoads and Marble Madness.
//
// Writing anywhere in $8000-$FFFF:
//
//   ---M -PPP   M: which screen   P: which 32 KB of the program
class Axrom : public Mapper {
  public:
    using Mapper::Mapper;  // the same constructor as Mapper

    Mirroring mirroring() const override;

  protected:
    size_t prgOffset(uint16_t address) const override;
    void writeRegister(uint16_t address, uint8_t value) override;

  private:
    size_t prgBank_ = 0;
    bool secondScreen_ = false;
};
