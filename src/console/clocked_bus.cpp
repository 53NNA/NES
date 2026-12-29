#include "src/console/clocked_bus.h"

ClockedBus::ClockedBus(Bus& bus, Clock& clock) : bus_(bus), clock_(clock) {}

uint8_t ClockedBus::read(uint16_t address) {
    clock_.beginCycle();
    uint8_t value = bus_.read(address);
    clock_.endCycle();
    return value;
}

void ClockedBus::write(uint16_t address, uint8_t value) {
    clock_.beginCycle();
    bus_.write(address, value);
    clock_.endCycle();
}
