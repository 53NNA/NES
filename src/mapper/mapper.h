#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "src/cartridge/cartridge.h"
#include "src/mapper/bank_table.h"
#include "src/memory/bus.h"

// The circuit inside a cartridge that decides which part of its memory the
// console sees.
//
// The CPU has room for only 32 KB of cartridge program and the graphics chip
// (PPU) for only 8 KB of tiles. Bigger games are cut into pieces called banks,
// and the program asks the mapper to swap them in when they are needed.
//
// This base class does what all mappers have in common. A new kind of mapper
// inherits from it and overrides the functions in the protected section.
class Mapper : public Bus {
  public:
    // Takes over the cartridge's data. Throws CartridgeError if its sizes are
    // not whole numbers of banks.
    explicit Mapper(Cartridge cartridge);

    // The bank table points into the cartridge's memory, so a copy would be wrong.
    Mapper(const Mapper&) = delete;
    Mapper& operator=(const Mapper&) = delete;

    // The CPU's side:
    //   $4020-$5FFF  nothing: reads give 0
    //   $6000-$7FFF  PRG RAM
    //   $8000-$FFFF  PRG ROM: writing here talks to the mapper instead
    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

    // The graphics chip's side: tiles at $0000-$1FFF. The PPU has its own bus,
    // so these are separate from read() and write().
    uint8_t readChr(uint16_t address) const;
    void writeChr(uint16_t address, uint8_t value);

    // From now on, the table always says where the banks are. Reading from the table
    // gives the same as read() and readChr(), but is faster.
    const BankTable& keepBankTable();

    // How this cartridge arranges the background screens. On simple boards this is
    // fixed. Others let the program change it.
    virtual Mirroring mirroring() const;

    // Some mappers watch what the console does and interrupt the CPU at the right
    // moment. The others ignore these.
    virtual void ppuAddressChanged(uint16_t address);  // the PPU uses this address now
    virtual void cpuCyclesPassed(int count);
    virtual bool irqRequested() const;
    void cpuCyclePassed() { cpuCyclesPassed(1); }

    // Does this mapper care about bit 12 of the PPU's address (A12)? If not, the
    // PPU saves time by not reporting the addresses it uses while it draws.
    virtual bool watchesA12() const;

    // How many lines does it still have to count until it interrupts the CPU? 0 if it
    // will not do that.
    virtual int linesUntilIrq() const;

    // The memory that a battery keeps alive, if the cartridge has one.
    const std::vector<uint8_t>& prgRam() const;

  protected:
    static constexpr size_t kPrgBankSize = 16 * 1024;
    static constexpr size_t kChrBankSize = 8 * 1024;

    // Which byte of PRG ROM appears at a CPU address in $8000-$FFFF? The result
    // may be past the end of the ROM; it then wraps around to the start.
    virtual size_t prgOffset(uint16_t address) const = 0;

    // Which byte of CHR appears at a PPU address in $0000-$1FFF? Wraps in the
    // same way. Without an override there is just one fixed bank.
    virtual size_t chrOffset(uint16_t address) const;

    // Which byte of PRG RAM appears at a CPU address in $6000-$7FFF? Without an
    // override there is just one fixed bank.
    virtual size_t prgRamOffset(uint16_t address) const;

    // The program wrote `value` to $8000-$FFFF. Ignored without an override.
    virtual void writeRegister(uint16_t address, uint8_t value);

    // Simple boards do not switch the ROM off during a write, so the CPU and the
    // ROM both drive the wires (a "bus conflict"). A 0 from either side wins,
    // which works out as AND. This returns what the mapper then sees. Games avoid
    // trouble by writing over a ROM byte that already holds the same value.
    uint8_t withBusConflict(uint16_t address, uint8_t value);

    size_t prgRomSize() const;

  private:
    void updateBankTable();

    Cartridge cartridge_;
    BankTable bankTable_;
    bool keepsBankTable_ = false;
};

// Where a nametable (0-3) starts in the PPU's memory. Nametables with the same start
// share their memory.
uint16_t nametableStart(Mirroring mirroring, int nametable);
