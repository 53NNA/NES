#include "src/mapper/mmc3.h"

namespace {

constexpr size_t kSmallPrgBankSize = 8 * 1024;
constexpr size_t kSmallChrBankSize = 1024;

// Bits of $8000
constexpr uint8_t kSwapPrg = 0x40;
constexpr uint8_t kSwapChr = 0x80;

// A12 also drops to 0 for a moment between two tiles. The chip only counts if it
// was 0 for longer than that.
constexpr int kShortestLowTime = 3;

}  // namespace

Mirroring Mmc3::mirroring() const {
    // A cartridge with memory for 4 screens does not connect this register.
    if (Mapper::mirroring() == Mirroring::FourScreen) {
        return Mirroring::FourScreen;
    }
    return horizontalMirroring_ ? Mirroring::Horizontal : Mirroring::Vertical;
}

size_t Mmc3::prgOffset(uint16_t address) const {
    size_t bankCount = prgRomSize() / kSmallPrgBankSize;
    int slot = (address - 0x8000) / kSmallPrgBankSize;  // 0-3

    // Slot 3 is always the last bank. Slots 0 and 2 can trade places.
    if ((bankSelect_ & kSwapPrg) != 0 && slot % 2 == 0) {
        slot = 2 - slot;
    }
    size_t bank = 0;
    switch (slot) {
        case 0:
            bank = banks_[6] & 0x3F;
            break;
        case 1:
            bank = banks_[7] & 0x3F;
            break;
        case 2:
            bank = bankCount - 2;
            break;
        case 3:
            bank = bankCount - 1;
            break;
    }
    return bank * kSmallPrgBankSize + address % kSmallPrgBankSize;
}

size_t Mmc3::chrOffset(uint16_t address) const {
    // Two banks of 2 KB and four of 1 KB. The two halves can trade places.
    if ((bankSelect_ & kSwapChr) != 0) {
        address ^= 0x1000;
    }
    int slot = address / kSmallChrBankSize;  // 0-7
    size_t bank = 0;
    if (slot < 4) {
        bank = (banks_[slot / 2] & 0xFE) + slot % 2;
    } else {
        bank = banks_[slot - 2];
    }
    return bank * kSmallChrBankSize + address % kSmallChrBankSize;
}

void Mmc3::writeRegister(uint16_t address, uint8_t value) {
    switch (address & 0xE001) {
        case 0x8000:
            bankSelect_ = value;
            break;
        case 0x8001:
            banks_[bankSelect_ & 0x07] = value;
            break;
        case 0xA000:
            horizontalMirroring_ = (value & 1) != 0;
            break;
        case 0xC000:
            linesToCount_ = value;
            break;
        case 0xC001:
            linesLeft_ = 0;
            restart_ = true;
            break;
        case 0xE000:
            irqEnabled_ = false;
            irq_ = false;
            break;
        case 0xE001:
            irqEnabled_ = true;
            break;
        default:
            break;
    }
}

void Mmc3::ppuAddressChanged(uint16_t address) {
    bool a12 = (address & 0x1000) != 0;
    if (a12 && !a12_ && cyclesLow_ >= kShortestLowTime) {
        countLine();
    }
    if (a12) {
        cyclesLow_ = 0;
    }
    a12_ = a12;
}

void Mmc3::cpuCyclesPassed(int count) {
    if (!a12_) {
        cyclesLow_ += count;
    }
}

void Mmc3::countLine() {
    if (linesLeft_ == 0 || restart_) {
        linesLeft_ = linesToCount_;
        restart_ = false;
    } else {
        linesLeft_--;
    }
    if (linesLeft_ == 0 && irqEnabled_) {
        irq_ = true;
    }
}

bool Mmc3::irqRequested() const { return irq_; }

bool Mmc3::watchesA12() const { return true; }

int Mmc3::linesUntilIrq() const {
    if (!irqEnabled_ || irq_) {
        return 0;
    }
    // Starting again takes one line.
    return linesLeft_ == 0 || restart_ ? linesToCount_ + 1 : linesLeft_;
}
