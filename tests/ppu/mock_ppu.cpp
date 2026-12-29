#include "tests/ppu/mock_ppu.h"

namespace {

constexpr uint16_t kStatus = 0x2002;
constexpr uint16_t kSpriteAddress = 0x2003;
constexpr uint16_t kSpriteData = 0x2004;

}  // namespace

uint8_t MockPpu::read(uint16_t address) {
    if (address == kStatus) {
        return status_;
    }
    if (address == kSpriteData) {
        return spriteMemory_[spriteAddress_];  // Reading does not move on.
    }
    return 0;
}

void MockPpu::write(uint16_t address, uint8_t value) {
    lastWrites_[address & 7] = value;

    if (address == kSpriteAddress) {
        spriteAddress_ = value;
    } else if (address == kSpriteData) {
        spriteMemory_[spriteAddress_] = value;
        spriteAddress_++;  // 8 bits, so it wraps from 255 to 0.
    }
}

void MockPpu::setStatus(uint8_t status) { status_ = status; }

uint8_t MockPpu::lastWrite(uint16_t address) const { return lastWrites_[address & 7]; }

const std::array<uint8_t, 256>& MockPpu::spriteMemory() const { return spriteMemory_; }
