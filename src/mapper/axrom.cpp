#include "src/mapper/axrom.h"

Mirroring Axrom::mirroring() const {
    return secondScreen_ ? Mirroring::SecondScreen : Mirroring::FirstScreen;
}

size_t Axrom::prgOffset(uint16_t address) const {
    return prgBank_ * 2 * kPrgBankSize + (address - 0x8000);
}

void Axrom::writeRegister(uint16_t /*address*/, uint8_t value) {
    // Some of these boards have bus conflicts and others do not. The games work
    // without them.
    prgBank_ = value & 0x07;
    secondScreen_ = (value & 0x10) != 0;
}
