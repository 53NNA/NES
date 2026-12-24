#include "src/mapper/cnrom.h"

size_t Cnrom::prgOffset(uint16_t address) const { return address - 0x8000; }

size_t Cnrom::chrOffset(uint16_t address) const { return chrBank_ * kChrBankSize + address; }

void Cnrom::selectBank(uint8_t value) { chrBank_ = value; }
