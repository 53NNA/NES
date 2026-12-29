#pragma once

#include "src/mapper/mapper.h"

// Mapper 2: switches the program. Used by games such as Mega Man and Contra.
//
//   $8000-$BFFF  the bank the program chose
//   $C000-$FFFF  always the last bank
//
// The fixed half holds the code that does the switching. Otherwise a program
// could swap itself out while it is running.
class Uxrom : public Mapper {
  public:
    using Mapper::Mapper;  // the same constructor as Mapper

  protected:
    size_t prgOffset(uint16_t address) const override;
    void writeRegister(uint16_t address, uint8_t value) override;

  private:
    size_t prgBank_ = 0;
};
