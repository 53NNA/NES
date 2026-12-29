#pragma once

#include <cstdint>

#include "src/mapper/mapper.h"
#include "src/memory/bus.h"
#include "src/ppu/open_bus.h"
#include "src/ppu/ppu_memory.h"
#include "src/ppu/scroll_registers.h"
#include "src/ppu/sprite_memory.h"

// The graphics chip (picture processing unit).
//
// The CPU cannot reach the PPU's memory directly. It has to go through these 8
// registers:
//
//   $2000  control   write
//   $2001  mask      write       what to show
//   $2002  status    read        reading also resets the order of $2005/$2006
//   $2003  sprite memory address write
//   $2004  sprite memory data    read and write
//   $2005  scroll    write twice
//   $2006  address   write twice
//   $2007  data      read and write, at the address from $2006
class Ppu : public Bus {
  public:
    // The mapper must outlive the PPU.
    explicit Ppu(Mapper& mapper);

    // Expects $2000-$2007. NesBus has already removed the mirroring.
    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

    // For tests and debugging tools. These have no side effects.
    const PpuMemory& memory() const;
    const SpriteMemory& spriteMemory() const;

  private:
    uint8_t readStatus();
    uint8_t readData();
    void moveToNextAddress();

    PpuMemory memory_;
    SpriteMemory spriteMemory_;
    ScrollRegisters scroll_;
    OpenBus openBus_;

    uint8_t control_ = 0;
    uint8_t mask_ = 0;
    uint8_t readBuffer_ = 0;  // what the next read of $2007 returns
};
