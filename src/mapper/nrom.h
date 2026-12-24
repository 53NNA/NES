#pragma once

#include "src/mapper/mapper.h"

// Mapper 0: no bank switching at all. Used by early games such as Donkey Kong
// and Super Mario Bros.
class Nrom : public Mapper {
  public:
    using Mapper::Mapper;  // the same constructor as Mapper

  protected:
    size_t prgOffset(uint16_t address) const override;
};
