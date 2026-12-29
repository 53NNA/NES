#include "src/mapper/mmc1.h"

#include <algorithm>

namespace {

constexpr size_t kSmallChrBankSize = 4 * 1024;
constexpr size_t kPrgRamBankSize = 8 * 1024;

}  // namespace

Mirroring Mmc1::mirroring() const {
    switch (control_ & 0x03) {
        case 0:
            return Mirroring::FirstScreen;
        case 1:
            return Mirroring::SecondScreen;
        case 2:
            return Mirroring::Vertical;
        default:
            return Mirroring::Horizontal;
    }
}

size_t Mmc1::prgOffset(uint16_t address) const {
    bool upperHalf = address >= 0xC000;
    size_t bank = prgBank_ & 0x0F;
    switch ((control_ >> 2) & 0x03) {
        case 0:
        case 1:  // switch all 32 KB
            bank = (bank & ~size_t{1}) + (upperHalf ? 1 : 0);
            break;
        case 2:  // the first bank stays at $8000
            bank = upperHalf ? bank : 0;
            break;
        case 3:  // the last bank stays at $C000
            bank = upperHalf ? std::min<size_t>(prgRomSize() / kPrgBankSize, 16) - 1 : bank;
            break;
    }
    // A bank number only reaches 256 KB. Cartridges with 512 KB use a spare bit of
    // the tile register to choose a half. Smaller ones wrap around.
    bank |= chrBank0_ & 0x10;
    return bank * kPrgBankSize + address % kPrgBankSize;
}

size_t Mmc1::chrOffset(uint16_t address) const {
    bool separateHalves = (control_ & 0x10) != 0;
    if (!separateHalves) {
        return (chrBank0_ >> 1) * kChrBankSize + address;
    }
    size_t bank = address < kSmallChrBankSize ? chrBank0_ : chrBank1_;
    return bank * kSmallChrBankSize + address % kSmallChrBankSize;
}

size_t Mmc1::prgRamOffset(uint16_t address) const {
    // A few cartridges have more than 8 KB. They use other spare bits of the tile
    // register to choose a bank.
    size_t bank = 0;
    if (prgRam().size() == 2 * kPrgRamBankSize) {
        bank = (chrBank0_ >> 3) & 0x01;
    } else if (prgRam().size() > 2 * kPrgRamBankSize) {
        bank = (chrBank0_ >> 2) & 0x03;
    }
    return bank * kPrgRamBankSize + address % kPrgRamBankSize;
}

void Mmc1::writeRegister(uint16_t address, uint8_t value) {
    if ((value & 0x80) != 0) {
        shift_ = 0;
        shiftCount_ = 0;
        control_ |= 0x0C;
        return;
    }

    shift_ |= (value & 1) << shiftCount_;
    shiftCount_++;
    if (shiftCount_ < 5) {
        return;
    }

    switch ((address >> 13) & 0x03) {
        case 0:
            control_ = shift_;
            break;
        case 1:
            chrBank0_ = shift_;
            break;
        case 2:
            chrBank1_ = shift_;
            break;
        case 3:
            prgBank_ = shift_;
            break;
    }
    shift_ = 0;
    shiftCount_ = 0;
}
