#include "src/console/oam_dma.h"

namespace {

// Each byte written to this PPU register goes to the next place in OAM.
constexpr uint16_t kOamDataRegister = 0x2004;

constexpr int kBytes = 256;

}  // namespace

uint8_t OamDma::read(uint16_t /*address*/) { return 0; }

void OamDma::write(uint16_t /*address*/, uint8_t value) {
    page_ = value;
    pending_ = true;
}

bool OamDma::pending() const { return pending_; }

int OamDma::run(Bus& bus, uint64_t cycle) {
    pending_ = false;

    uint16_t source = page_ << 8;
    for (int i = 0; i < kBytes; i++) {
        bus.write(kOamDataRegister, bus.read(source + i));
    }

    // One cycle to pause the CPU, then a read and a write for each byte. Reads
    // can only happen on even cycles, so sometimes it has to wait one more.
    int cycles = 1 + 2 * kBytes;
    if (cycle % 2 == 1) {
        cycles++;
    }
    return cycles;
}
