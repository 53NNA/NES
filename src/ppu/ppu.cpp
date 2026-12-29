#include "src/ppu/ppu.h"

namespace {

constexpr uint16_t kControl = 0x2000;
constexpr uint16_t kMask = 0x2001;
constexpr uint16_t kStatus = 0x2002;
constexpr uint16_t kSpriteAddress = 0x2003;
constexpr uint16_t kSpriteData = 0x2004;
constexpr uint16_t kScroll = 0x2005;
constexpr uint16_t kAddress = 0x2006;
constexpr uint16_t kData = 0x2007;

constexpr uint16_t kPalettes = 0x3F00;

// Bits of $2000
constexpr uint8_t kMoveDown = 0x04;  // $2007 moves by a row instead of a byte

// Bits of $2001
constexpr uint8_t kGrayscale = 0x01;

}  // namespace

Ppu::Ppu(Mapper& mapper) : memory_(mapper) {}

uint8_t Ppu::read(uint16_t address) {
    switch (address) {
        case kStatus:
            openBus_.drive(readStatus(), 0xE0);  // There are only 3 flags.
            break;
        case kSpriteData:
            openBus_.drive(spriteMemory_.read(), 0xFF);
            break;
        case kData: {
            bool isColor = scroll_.address() >= kPalettes;
            openBus_.drive(readData(), isColor ? 0x3F : 0xFF);
            break;
        }
        default:
            break;  // Write-only: the program gets what is left on the bus.
    }
    return openBus_.value();
}

void Ppu::write(uint16_t address, uint8_t value) {
    openBus_.drive(value, 0xFF);

    switch (address) {
        case kControl:
            control_ = value;
            scroll_.writeControl(value);
            break;
        case kMask:
            mask_ = value;
            break;
        case kSpriteAddress:
            spriteMemory_.setAddress(value);
            break;
        case kSpriteData:
            spriteMemory_.write(value);
            break;
        case kScroll:
            scroll_.writeScroll(value);
            break;
        case kAddress:
            scroll_.writeAddress(value);
            break;
        case kData:
            memory_.write(scroll_.address(), value);
            moveToNextAddress();
            break;
        default:
            break;
    }
}

uint8_t Ppu::readStatus() {
    scroll_.resetWriteOrder();
    return 0;
}

uint8_t Ppu::readData() {
    // Memory is too slow to answer in time, so a read returns the byte fetched
    // by the read before it, and fetches a new one for the next.
    uint16_t address = scroll_.address();
    uint8_t result = readBuffer_;
    readBuffer_ = memory_.read(address);

    if (address >= kPalettes) {
        // Palettes are inside the PPU and answer right away. The buffer still
        // gets a byte from outside: the nametable "underneath" the palettes.
        result = memory_.read(address);
        if ((mask_ & kGrayscale) != 0) {
            result &= 0x30;
        }
        readBuffer_ = memory_.read(address - 0x1000);
    }

    moveToNextAddress();
    return result;
}

void Ppu::moveToNextAddress() { scroll_.addToAddress((control_ & kMoveDown) != 0 ? 32 : 1); }

const PpuMemory& Ppu::memory() const { return memory_; }

const SpriteMemory& Ppu::spriteMemory() const { return spriteMemory_; }
