#include "src/console/clocked_bus.h"

namespace {

// Is there only memory at this address? Then the other hardware does not notice that
// the CPU uses it, and does not have to catch up first. Writing to a cartridge's ROM
// is different: that gives orders to the mapper.
bool isMemory(uint16_t address, bool writing) {
    if (address < 0x2000) {
        return true;
    }
    return address >= 0x6000 && (address < 0x8000 || !writing);
}

// The PPU's 8 registers repeat all the way up to $3FFF.
bool isPpuRegister(uint16_t address, uint16_t reg) { return (address & 0xE007) == reg; }

constexpr uint16_t kPpuStatus = 0x2002;
constexpr uint16_t kSpriteData = 0x2004;

}  // namespace

ClockedBus::ClockedBus(Bus& bus, Clock& clock, Dmc& dmc) : bus_(bus), clock_(clock), dmc_(dmc) {}

ClockedBus::ClockedBus(NesBus& bus, Clock& clock, Dmc& dmc)
    : bus_(bus), nesBus_(&bus), clock_(clock), dmc_(dmc) {}

uint8_t ClockedBus::read(uint16_t address) {
    serveDmc();
    if (isMemory(address, false)) {
        clock_.passCycle();
        return nesBus_ != nullptr ? nesBus_->read(address) : bus_.read(address);
    }
    bool isStatus = isPpuRegister(address, kPpuStatus);
    if (isStatus && clock_.canReadStatusEarly()) {
        uint8_t value = bus_.read(address);
        clock_.passCycle();
        return value;
    }
    clock_.beginCycle();
    uint8_t value = bus_.read(address);
    clock_.endCycle();
    if (isStatus) {
        clock_.planStatusReads();
    }
    return value;
}

void ClockedBus::write(uint16_t address, uint8_t value) {
    // The DMC has to wait here: the CPU cannot be paused while it writes.
    if (isMemory(address, true)) {
        clock_.passCycle();
        bus_.write(address, value);
        return;
    }
    bool isSpriteData = isPpuRegister(address, kSpriteData);
    if (isSpriteData && clock_.canWriteSpritesEarly()) {
        bus_.write(address, value);
        clock_.passCycle();
        return;
    }
    clock_.beginCycle();
    bus_.write(address, value);
    clock_.endCycle();
    if (isSpriteData) {
        clock_.planSpriteWrites();
    }
}

void ClockedBus::idle(int cycles) {
    for (int i = 0; i < cycles; i++) {
        serveDmc();
        clock_.passCycle();
    }
}

void ClockedBus::serveDmc() {
    if (!dmc_.needsByte()) {
        return;
    }
    uint64_t start = clock_.cycles();

    clock_.passCycle();  // The CPU stops...
    clock_.passCycle();  // ...and the DMC gets ready.
    if (clock_.cycles() % 2 == 0) {
        clock_.passCycle();  // It can only read in every second cycle.
    }
    clock_.beginCycle();
    dmc_.giveByte(bus_.read(dmc_.byteAddress()));
    clock_.endCycle();

    waitedCycles_ += clock_.cycles() - start;
}

uint64_t ClockedBus::waitedCycles() const { return waitedCycles_; }
