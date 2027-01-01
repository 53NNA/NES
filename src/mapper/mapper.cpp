#include "src/mapper/mapper.h"

#include <string>
#include <utility>

#include "src/cartridge/cartridge_error.h"

namespace {

constexpr uint16_t kPrgRamStart = 0x6000;
constexpr uint16_t kPrgRomStart = 0x8000;
constexpr uint16_t kChrAddressMask = 0x1FFF;
constexpr size_t kPrgRamUnit = 8 * 1024;

// Most accesses are already in range. Only divide for banks that wrap.
size_t wrapped(size_t offset, size_t size) { return offset < size ? offset : offset % size; }

void checkSize(const std::string& name, size_t size, size_t unit) {
    if (size == 0 || size % unit != 0) {
        throw CartridgeError(name + " must be a multiple of " + std::to_string(unit) +
                             " bytes, but it is " + std::to_string(size));
    }
}

}  // namespace

Mapper::Mapper(Cartridge cartridge) : cartridge_(std::move(cartridge)) {
    checkSize("PRG ROM", cartridge_.prgRom.size(), kPrgBankSize);
    checkSize("CHR", cartridge_.chr.size(), kChrBankSize);
    checkSize("PRG RAM", cartridge_.prgRam.size(), kPrgRamUnit);
}

uint8_t Mapper::read(uint16_t address) {
    if (address >= kPrgRomStart) {
        return cartridge_.prgRom[wrapped(prgOffset(address), cartridge_.prgRom.size())];
    }
    if (address >= kPrgRamStart) {
        return cartridge_.prgRam[prgRamOffset(address) % cartridge_.prgRam.size()];
    }
    return 0;
}

void Mapper::write(uint16_t address, uint8_t value) {
    if (address >= kPrgRomStart) {
        writeRegister(address, value);
    } else if (address >= kPrgRamStart) {
        cartridge_.prgRam[prgRamOffset(address) % cartridge_.prgRam.size()] = value;
    }
}

uint8_t Mapper::readChr(uint16_t address) const {
    size_t offset = chrOffset(address & kChrAddressMask);
    return cartridge_.chr[wrapped(offset, cartridge_.chr.size())];
}

void Mapper::writeChr(uint16_t address, uint8_t value) {
    if (cartridge_.chrIsRam) {
        size_t offset = chrOffset(address & kChrAddressMask);
        cartridge_.chr[offset % cartridge_.chr.size()] = value;
    }
}

Mirroring Mapper::mirroring() const { return cartridge_.mirroring; }

void Mapper::ppuAddressChanged(uint16_t /*address*/) {}

void Mapper::cpuCyclesPassed(int /*count*/) {}

bool Mapper::irqRequested() const { return false; }

bool Mapper::watchesA12() const { return false; }

bool Mapper::mayInterruptSoon() const { return false; }

const std::vector<uint8_t>& Mapper::prgRam() const { return cartridge_.prgRam; }

size_t Mapper::chrOffset(uint16_t address) const { return address; }

size_t Mapper::prgRamOffset(uint16_t address) const { return address - kPrgRamStart; }

void Mapper::writeRegister(uint16_t /*address*/, uint8_t /*value*/) {}

uint8_t Mapper::withBusConflict(uint16_t address, uint8_t value) { return value & read(address); }

size_t Mapper::prgRomSize() const { return cartridge_.prgRom.size(); }
