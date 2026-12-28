#pragma once

#include <cstdint>

#include "src/io/controller.h"
#include "src/io/oam_dma.h"
#include "src/memory/bus.h"

// The registers at $4000-$4017. The CPU controls other hardware through them:
//
//   address      writing                       reading
//   $4000-$4013  sound chip (APU) channels     nothing
//   $4014        start copying sprites (DMA)   nothing
//   $4015        APU: turn channels on or off  APU status
//   $4016        strobe for both controllers   controller 1
//   $4017        APU frame counter             controller 2
//
// Writing and reading the same address can reach completely different hardware.
class IoRegisters : public Bus {
  public:
    // Does not own the hardware, so it must outlive this object.
    IoRegisters(Controller& controller1, Controller& controller2, OamDma& oamDma);

    // Pass nullptr to unplug it. Without an APU, writes to it are ignored.
    void connectApu(Bus* apu);

    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

  private:
    Controller& controller1_;
    Controller& controller2_;
    OamDma& oamDma_;
    Bus* apu_ = nullptr;
};
