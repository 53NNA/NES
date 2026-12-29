#pragma once

#include "src/console/clock.h"
#include "src/memory/bus.h"

// Sits between the CPU and the real bus, and lets one cycle pass for each byte
// that is read or written.
//
// Our CPU runs a whole instruction in one go. Without this, the PPU would only
// catch up afterwards, and a program that reads the PPU's status would always
// see how it was before the instruction started.
class ClockedBus : public Bus {
  public:
    ClockedBus(Bus& bus, Clock& clock);

    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

  private:
    Bus& bus_;
    Clock& clock_;
};
