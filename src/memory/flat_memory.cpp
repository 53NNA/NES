#include "src/memory/flat_memory.h"

uint8_t FlatMemory::read(uint16_t address) { return bytes_[address]; }

void FlatMemory::write(uint16_t address, uint8_t value) { bytes_[address] = value; }
