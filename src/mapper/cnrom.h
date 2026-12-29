#pragma once

#include "src/mapper/mapper.h"

// Mapper 3: the program is fixed like NROM, but all 8 KB of tiles can be
// switched at once. Used by games such as Gradius.
class Cnrom : public Mapper {
  public:
    using Mapper::Mapper;  // the same constructor as Mapper

  protected:
    size_t prgOffset(uint16_t address) const override;
    size_t chrOffset(uint16_t address) const override;
    void writeRegister(uint16_t address, uint8_t value) override;

  private:
    size_t chrBank_ = 0;
};
