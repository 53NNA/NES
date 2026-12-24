#include "src/mapper/nrom.h"

size_t Nrom::prgOffset(uint16_t address) const {
    // A 16 KB program fills only half of the space. Mapper wraps the offset, so
    // the same 16 KB appears again at $C000.
    return address - 0x8000;
}
