#pragma once

#include <vector>

#include "src/memory/bus.h"

// Stands in for the graphics chip and collects the sprite data sent to it.
class FakePpu : public Bus {
  public:
    uint8_t read(uint16_t /*address*/) override { return 0; }

    void write(uint16_t address, uint8_t value) override {
        if (address == 0x2004) {
            spriteData.push_back(value);
        }
    }

    std::vector<uint8_t> spriteData;
};
