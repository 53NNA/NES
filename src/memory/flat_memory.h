#pragma once

#include <array>
#include <cstdint>

#include "src/memory/bus.h"

// 64 KB of plain RAM: one byte for every address the CPU can reach.
//
// A real NES is not laid out like this, but it is the simplest thing that lets
// us run and test the CPU on its own.
class FlatMemory : public Bus {
  public:
    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

  private:
    std::array<uint8_t, 65536> bytes_{};
};
