#include "src/ppu/ppu_memory.h"

namespace {

constexpr uint16_t kNametableSize = 0x0400;

}  // namespace

PpuMemory::PpuMemory(Mapper& mapper) : mapper_(mapper) {}

void PpuMemory::useBankTable(const BankTable& table) { banks_ = &table; }

uint8_t PpuMemory::readCartridge(uint16_t address) const { return mapper_.readChr(address); }

void PpuMemory::write(uint16_t address, uint8_t value) {
    address &= kAddressMask;
    if (address < kNametables) {
        mapper_.writeChr(address, value);
    } else if (address < kPalettes) {
        nametables_[nametableIndex(address)] = value;
    } else {
        palettes_[paletteIndex(address)] = value & 0x3F;  // Colors have 6 bits.
    }
}

void PpuMemory::setAddress(uint16_t address) {
    address_ = address & kAddressMask;
    mapper_.ppuAddressChanged(address_);
}

uint8_t PpuMemory::fetch(uint16_t address) {
    setAddress(address);
    return read(address);
}

size_t PpuMemory::findNametable(uint16_t address) const {
    int nametable = (address / kNametableSize) % 4;  // 0 1
    int offset = address % kNametableSize;           // 2 3
    return nametableStart(mapper_.mirroring(), nametable) + offset;
}
