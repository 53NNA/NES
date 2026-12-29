#include "src/ppu/sprite_memory.h"

void SpriteMemory::setAddress(uint8_t address) { address_ = address; }

uint8_t SpriteMemory::read() const { return at(address_); }

void SpriteMemory::write(uint8_t value) {
    if (address_ % 4 == 2) {
        value &= 0b11100011;  // The chip has no memory for the other bits.
    }
    bytes_[address_] = value;
    address_++;  // 8 bits, so it wraps from 255 to 0.
}

uint8_t SpriteMemory::at(uint8_t address) const { return bytes_[address]; }
