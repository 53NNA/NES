#include "src/memory/nes_bus.h"

namespace {

// The last address of each region.
constexpr uint16_t kRamEnd = 0x1FFF;
constexpr uint16_t kPpuEnd = 0x3FFF;
constexpr uint16_t kApuAndControllersEnd = 0x4017;
constexpr uint16_t kTestRegistersEnd = 0x401F;

// One register in the middle of the APU region belongs to other hardware.
constexpr uint16_t kOamDmaRegister = 0x4014;

// Keeping only the low 11 bits makes the 2 KB of RAM repeat.
constexpr uint16_t kRamMask = 0x07FF;

// Turns any mirrored PPU address into the real one, $2000-$2007. Addresses
// outside the PPU's region are not mirrored and stay as they are.
uint16_t removePpuMirroring(uint16_t address) {
    if (address > kRamEnd && address <= kPpuEnd) {
        return 0x2000 | (address & 0x0007);
    }
    return address;
}

}  // namespace

void NesBus::connectPpu(Bus* ppu) { ppu_ = ppu; }

void NesBus::connectApuAndControllers(Bus* apuAndControllers) {
    apuAndControllers_ = apuAndControllers;
}

void NesBus::connectOamDma(Bus* oamDma) { oamDma_ = oamDma; }

void NesBus::connectCartridge(Bus* cartridge) { cartridge_ = cartridge; }

uint8_t NesBus::read(uint16_t address) {
    if (address <= kRamEnd) {
        lastValue_ = ram_[address & kRamMask];
        return lastValue_;
    }

    Bus* device = deviceAt(address);
    if (device != nullptr) {
        lastValue_ = device->read(removePpuMirroring(address));
    }
    return lastValue_;
}

void NesBus::write(uint16_t address, uint8_t value) {
    lastValue_ = value;

    if (address <= kRamEnd) {
        ram_[address & kRamMask] = value;
        return;
    }

    Bus* device = deviceAt(address);
    if (device != nullptr) {
        device->write(removePpuMirroring(address), value);
    }
}

Bus* NesBus::deviceAt(uint16_t address) const {
    if (address <= kRamEnd) {
        return nullptr;  // The RAM is not a separate device.
    } else if (address <= kPpuEnd) {
        return ppu_;
    } else if (address == kOamDmaRegister) {
        return oamDma_;
    } else if (address <= kApuAndControllersEnd) {
        return apuAndControllers_;
    } else if (address <= kTestRegistersEnd) {
        return nullptr;
    } else {
        return cartridge_;
    }
}
