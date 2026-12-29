#pragma once

#include <array>
#include <cstdint>

#include "src/memory/bus.h"

// A simple stand-in for the graphics chip (PPU), for tests of other parts.
//
// It draws nothing and has no timing, so it never starts vertical blank or
// sends an NMI. It only does enough for the rest of the console to talk to it:
//
//   $2002  reads give whatever setStatus() was given
//   $2003  chooses a position in sprite memory
//   $2004  reads or writes sprite memory at that position
//
// The other registers just remember the last value written to them.
class MockPpu : public Bus {
  public:
    // Expects $2000-$2007. NesBus has already removed the mirroring.
    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

    // Chooses what a program sees at $2002. Bit 7 means "in vertical blank".
    void setStatus(uint8_t status);

    // The last value written to a register, or 0 if there was none.
    uint8_t lastWrite(uint16_t address) const;

    // 256 bytes that describe 64 sprites. DMA fills this.
    const std::array<uint8_t, 256>& spriteMemory() const;

  private:
    std::array<uint8_t, 8> lastWrites_{};
    std::array<uint8_t, 256> spriteMemory_{};
    uint8_t spriteAddress_ = 0;
    uint8_t status_ = 0;
};
