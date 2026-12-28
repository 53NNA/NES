#include "src/io/io_registers.h"

namespace {

constexpr uint16_t kFirstRegister = 0x4000;
constexpr uint16_t kLastRegister = 0x4017;

constexpr uint16_t kOamDma = 0x4014;
constexpr uint16_t kApuStatus = 0x4015;
constexpr uint16_t kController1 = 0x4016;  // writing here strobes both controllers
constexpr uint16_t kController2 = 0x4017;  // writing here goes to the APU

// What is left on the bus when nothing answers. To read $4016, the CPU has just
// fetched the high byte of that address, $40, so that is still on the wires.
constexpr uint8_t kOpenBus = 0x40;

}  // namespace

IoRegisters::IoRegisters(Controller& controller1, Controller& controller2, OamDma& oamDma)
    : controller1_(controller1), controller2_(controller2), oamDma_(oamDma) {}

void IoRegisters::connectApu(Bus* apu) { apu_ = apu; }

uint8_t IoRegisters::read(uint16_t address) {
    // A controller only drives the lowest bit. Some games compare the whole
    // byte with $40 or $41, so the leftover bits matter.
    if (address == kController1) {
        return kOpenBus | controller1_.read();
    }
    if (address == kController2) {
        return kOpenBus | controller2_.read();
    }
    if (address == kApuStatus && apu_ != nullptr) {
        return apu_->read(address);
    }
    return kOpenBus;
}

void IoRegisters::write(uint16_t address, uint8_t value) {
    if (address < kFirstRegister || address > kLastRegister) {
        return;
    }
    if (address == kOamDma) {
        oamDma_.request(value);
    } else if (address == kController1) {
        // Both controllers share the strobe wire, which is the lowest bit.
        bool strobe = (value & 1) != 0;
        controller1_.setStrobe(strobe);
        controller2_.setStrobe(strobe);
    } else if (apu_ != nullptr) {
        apu_->write(address, value);
    }
}
