#include "src/ppu/ppu_memory.h"

namespace {

constexpr uint16_t kAddressMask = 0x3FFF;
constexpr uint16_t kNametables = 0x2000;
constexpr uint16_t kPalettes = 0x3F00;

constexpr uint16_t kNametableSize = 0x0400;

// Color 0 of every palette is transparent, so the sprite palettes do not need
// their own. $3F10, $3F14, $3F18 and $3F1C are the same bytes as $3F00, $3F04,
// $3F08 and $3F0C.
size_t paletteIndex(uint16_t address) {
    size_t index = address & 0x1F;
    if (index % 4 == 0) {
        index &= 0x0F;
    }
    return index;
}

}  // namespace

PpuMemory::PpuMemory(Mapper& mapper) : mapper_(mapper) {}

uint8_t PpuMemory::read(uint16_t address) const {
    address &= kAddressMask;
    if (address < kNametables) {
        return mapper_.readChr(address);
    }
    if (address < kPalettes) {
        return nametables_[nametableIndex(address)];
    }
    return palettes_[paletteIndex(address)];
}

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

size_t PpuMemory::nametableIndex(uint16_t address) const {
    int nametable = (address / kNametableSize) % 4;  // 0 1
    int offset = address % kNametableSize;           // 2 3

    int block = nametable;
    switch (mapper_.mirroring()) {
        case Mirroring::Horizontal:
            block = nametable / 2;  // 0 0
            break;                  // 1 1
        case Mirroring::Vertical:
            block = nametable % 2;  // 0 1
            break;                  // 0 1
        case Mirroring::FourScreen:
            break;
        case Mirroring::FirstScreen:
            block = 0;
            break;
        case Mirroring::SecondScreen:
            block = 1;
            break;
    }
    return block * kNametableSize + offset;
}
