#pragma once

#include <cstdint>

#include "src/memory/bus.h"

// Copies 256 bytes of sprite data to the graphics chip (PPU) in one go.
//
// DMA means "direct memory access": the copying is done by a separate circuit
// instead of by CPU instructions, which would be several times slower. OAM is
// the PPU's memory for sprites ("object attribute memory").
//
// A program starts it by writing a page number to $4014. Writing $02 copies
// $0200-$02FF. The CPU is paused until the copy is done.
class OamDma : public Bus {
  public:
    // The register at $4014. Writing requests a copy. It cannot be read.
    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

    // True if a copy was requested and has not run yet.
    bool pending() const;

    // Does the copy and returns how many cycles the CPU was paused for.
    // `cycle` is the number of the CPU cycle on which the pause starts.
    int run(Bus& bus, uint64_t cycle);

  private:
    uint8_t page_ = 0;
    bool pending_ = false;
};
