#include "src/ppu/scroll_registers.h"

namespace {

constexpr uint16_t kCoarseX = 0b000'00'00000'11111;
constexpr uint16_t kCoarseY = 0b000'00'11111'00000;
constexpr uint16_t kNametableX = 0b000'01'00000'00000;
constexpr uint16_t kNametableY = 0b000'10'00000'00000;
constexpr uint16_t kFineY = 0b111'00'00000'00000;

constexpr uint16_t kHorizontal = kNametableX | kCoarseX;
constexpr uint16_t kVertical = kFineY | kNametableY | kCoarseY;

// Returns `target` with the bits in `mask` replaced by those from `bits`.
uint16_t replace(uint16_t target, uint16_t mask, uint16_t bits) {
    return (target & ~mask) | (bits & mask);
}

}  // namespace

void ScrollRegisters::writeControl(uint8_t value) {
    next_ = replace(next_, kNametableX | kNametableY, value << 10);
}

void ScrollRegisters::writeScroll(uint8_t value) {
    // A tile is 8 pixels, so the low 3 bits are the position inside the tile.
    if (!secondWrite_) {
        next_ = replace(next_, kCoarseX, value >> 3);
        fineX_ = value & 0x07;
    } else {
        next_ = replace(next_, kCoarseY, (value >> 3) << 5);
        next_ = replace(next_, kFineY, (value & 0x07) << 12);
    }
    secondWrite_ = !secondWrite_;
}

void ScrollRegisters::writeAddress(uint8_t value) {
    if (!secondWrite_) {
        // Addresses have 14 bits, so the top bit of the position becomes 0.
        next_ = replace(next_, 0x7F00, (value & 0x3F) << 8);
    } else {
        next_ = replace(next_, 0x00FF, value);
        current_ = next_;
    }
    secondWrite_ = !secondWrite_;
}

void ScrollRegisters::resetWriteOrder() { secondWrite_ = false; }

uint16_t ScrollRegisters::address() const { return current_ & 0x3FFF; }

void ScrollRegisters::addToAddress(uint16_t amount) { current_ = (current_ + amount) & 0x7FFF; }

uint16_t ScrollRegisters::tileAddress() const { return 0x2000 | (current_ & 0x0FFF); }

uint16_t ScrollRegisters::attributeAddress() const {
    // The colors are in the last 64 bytes of the nametable: 8 rows of 8 bytes.
    int column = (current_ & kCoarseX) / 4;
    int row = ((current_ & kCoarseY) >> 5) / 4;
    return 0x23C0 | (current_ & (kNametableX | kNametableY)) | (row * 8 + column);
}

int ScrollRegisters::attributeShift() const {
    // Bits 1-0 top left, 3-2 top right, 5-4 bottom left, 7-6 bottom right.
    bool right = (current_ & 0x0002) != 0;   // bit 1 of coarse X
    bool bottom = (current_ & 0x0040) != 0;  // bit 1 of coarse Y
    return (right ? 2 : 0) + (bottom ? 4 : 0);
}

int ScrollRegisters::fineX() const { return fineX_; }

int ScrollRegisters::fineY() const { return (current_ & kFineY) >> 12; }

void ScrollRegisters::moveRightOneTile() {
    if ((current_ & kCoarseX) == kCoarseX) {
        current_ &= ~kCoarseX;    // back to column 0...
        current_ ^= kNametableX;  // ...of the nametable next to this one
    } else {
        current_++;
    }
}

void ScrollRegisters::moveDownOnePixel() {
    if (fineY() < 7) {
        current_ += 0x1000;
        return;
    }
    current_ &= ~kFineY;

    int row = (current_ & kCoarseY) >> 5;
    if (row == 29) {
        row = 0;  // The last row of tiles: go on to the nametable below.
        current_ ^= kNametableY;
    } else if (row == 31) {
        row = 0;  // Past the end, among the colors: the chip just wraps.
    } else {
        row++;
    }
    current_ = replace(current_, kCoarseY, row << 5);
}

void ScrollRegisters::copyHorizontal() { current_ = replace(current_, kHorizontal, next_); }

void ScrollRegisters::copyVertical() { current_ = replace(current_, kVertical, next_); }
