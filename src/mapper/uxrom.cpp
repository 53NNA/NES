#include "src/mapper/uxrom.h"

size_t Uxrom::prgOffset(uint16_t address) const {
    if (address >= 0xC000) {
        size_t lastBankStart = prgRomSize() - kPrgBankSize;
        return lastBankStart + (address - 0xC000);
    }
    return prgBank_ * kPrgBankSize + (address - 0x8000);
}

void Uxrom::writeRegister(uint16_t address, uint8_t value) {
    prgBank_ = withBusConflict(address, value);
}
