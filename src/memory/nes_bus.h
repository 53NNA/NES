#pragma once

#include <array>
#include <cstdint>

#include "src/mapper/bank_table.h"
#include "src/memory/bus.h"

// The NES memory map: decides which hardware answers at each CPU address.
//
//   $0000-$1FFF  2 KB of RAM, repeated 4 times
//   $2000-$3FFF  graphics chip (PPU): 8 registers, repeated 1024 times
//   $4000-$4017  I/O registers: sound chip, controllers and sprite copying
//   $4018-$401F  nothing (factory test registers)
//   $4020-$FFFF  cartridge
//
// The repeats are called mirroring. The console saves money by not connecting
// every address wire, so several addresses reach the same byte.
class NesBus final : public Bus {
  public:
    // The RAM is built in; everything else is plugged in here. The bus does not
    // own the devices, so they must outlive it. Pass nullptr to unplug one.
    void connectPpu(Bus* ppu);
    void connectIoRegisters(Bus* ioRegisters);
    void connectCartridge(Bus* cartridge);

    // Looks up the cartridge's program in this table from now on, which is faster than
    // asking the cartridge. It must belong to the cartridge that is connected.
    void useBankTable(const BankTable& table);

    // Reading where nothing is connected returns the last value that was on the
    // bus, because the wires hold their charge for a moment. This is known as
    // "open bus". Writing there does nothing.
    uint8_t read(uint16_t address) override {
        if (address <= kRamEnd) {
            lastValue_ = ram_[address & kRamMask];
        } else if (address >= kProgramStart && banks_ != nullptr) {
            lastValue_ = banks_->readPrg(address);
        } else {
            readDevice(address);
        }
        return lastValue_;
    }
    void write(uint16_t address, uint8_t value) override;

  private:
    static constexpr uint16_t kRamEnd = 0x1FFF;  // its last address
    static constexpr uint16_t kProgramStart = 0x8000;

    // Keeping only the low 11 bits makes the 2 KB of RAM repeat.
    static constexpr uint16_t kRamMask = 0x07FF;

    void readDevice(uint16_t address);

    // The device that answers at an address above the RAM, or nullptr if none.
    Bus* deviceAt(uint16_t address) const;

    std::array<uint8_t, 2048> ram_{};
    Bus* ppu_ = nullptr;
    Bus* ioRegisters_ = nullptr;
    Bus* cartridge_ = nullptr;
    const BankTable* banks_ = nullptr;
    uint8_t lastValue_ = 0;
};
