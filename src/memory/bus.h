#pragma once

#include <cstdint>

// The wires between the CPU and everything else.
//
// The CPU can only put a 16-bit address on the bus and read or write one byte
// there. It does not know whether RAM, the graphics chip or a cartridge answers.
class Bus {
  public:
    virtual ~Bus() = default;

    virtual uint8_t read(uint16_t address) = 0;
    virtual void write(uint16_t address, uint8_t value) = 0;
};
