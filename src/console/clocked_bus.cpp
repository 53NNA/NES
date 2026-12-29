#include "src/console/clocked_bus.h"

ClockedBus::ClockedBus(Bus& bus, Clock& clock, Dmc& dmc) : bus_(bus), clock_(clock), dmc_(dmc) {}

uint8_t ClockedBus::read(uint16_t address) {
    serveDmc();
    clock_.beginCycle();
    uint8_t value = bus_.read(address);
    clock_.endCycle();
    return value;
}

void ClockedBus::write(uint16_t address, uint8_t value) {
    // The DMC has to wait here: the CPU cannot be paused while it writes.
    clock_.beginCycle();
    bus_.write(address, value);
    clock_.endCycle();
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
