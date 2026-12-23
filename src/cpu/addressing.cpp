#include "src/cpu/addressing.h"

namespace {

uint8_t fetchByte(Registers& reg, Bus& bus) {
    uint8_t value = bus.read(reg.pc);
    reg.pc++;
    return value;
}

uint16_t fetchWord(Registers& reg, Bus& bus) {
    uint8_t low = fetchByte(reg, bus);
    uint8_t high = fetchByte(reg, bus);
    return (high << 8) | low;
}

// Reads an address, but wraps from the end of a page back to its start instead
// of moving on to the next page. The chip only increments the low byte here.
uint16_t readWordWithinPage(Bus& bus, uint16_t address) {
    uint16_t page = address & 0xFF00;
    uint8_t nextLow = (address & 0xFF) + 1;
    uint8_t low = bus.read(address);
    uint8_t high = bus.read(page | nextLow);
    return (high << 8) | low;
}

Operand addOffset(uint16_t base, int offset) {
    uint16_t address = base + offset;
    bool pageCrossed = (base & 0xFF00) != (address & 0xFF00);
    return {address, pageCrossed};
}

}  // namespace

uint16_t readWord(Bus& bus, uint16_t address) {
    uint8_t low = bus.read(address);
    uint8_t high = bus.read(address + 1);
    return (high << 8) | low;
}

Operand resolveOperand(AddressingMode mode, Registers& reg, Bus& bus) {
    switch (mode) {
        case AddressingMode::Implied:
        case AddressingMode::Accumulator:
            return {};

        case AddressingMode::Immediate: {
            // The data sits right after the opcode, so its address is PC itself.
            uint16_t address = reg.pc;
            reg.pc++;
            return {address, false};
        }

        case AddressingMode::ZeroPage:
            return {fetchByte(reg, bus), false};

        case AddressingMode::ZeroPageX: {
            // Storing the sum in 8 bits makes it wrap: $FF + 1 is $00, not $0100.
            uint8_t address = fetchByte(reg, bus) + reg.x;
            return {address, false};
        }

        case AddressingMode::ZeroPageY: {
            uint8_t address = fetchByte(reg, bus) + reg.y;
            return {address, false};
        }

        case AddressingMode::Relative: {
            // The distance is signed (-128..127) and counts from the instruction
            // after the branch, which is where PC points once we have fetched it.
            int8_t distance = static_cast<int8_t>(fetchByte(reg, bus));
            return addOffset(reg.pc, distance);
        }

        case AddressingMode::Absolute:
            return {fetchWord(reg, bus), false};

        case AddressingMode::AbsoluteX:
            return addOffset(fetchWord(reg, bus), reg.x);

        case AddressingMode::AbsoluteY:
            return addOffset(fetchWord(reg, bus), reg.y);

        case AddressingMode::Indirect:
            // A famous 6502 bug: JMP ($10FF) reads its target from $10FF and
            // $1000, not $10FF and $1100. Real games rely on correct emulation.
            return {readWordWithinPage(bus, fetchWord(reg, bus)), false};

        case AddressingMode::IndirectX: {
            uint8_t pointer = fetchByte(reg, bus) + reg.x;
            return {readWordWithinPage(bus, pointer), false};
        }

        case AddressingMode::IndirectY: {
            uint8_t pointer = fetchByte(reg, bus);
            return addOffset(readWordWithinPage(bus, pointer), reg.y);
        }
    }
    return {};
}
