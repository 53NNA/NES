#include "src/cpu/alu.h"

namespace alu {

AddResult add(uint8_t left, uint8_t right, bool carryIn) {
    // Add in 16 bits so the ninth bit (the carry) is not lost.
    uint16_t sum = left + right + (carryIn ? 1 : 0);
    uint8_t value = sum & 0xFF;

    // Signed overflow happens when both inputs have the same sign but the
    // result has the other one, such as 127 + 1 = -128.
    bool overflow = ((left ^ value) & (right ^ value) & 0x80) != 0;

    return {value, sum > 0xFF, overflow};
}

AddResult subtract(uint8_t left, uint8_t right, bool carryIn) {
    // In two's complement, -right equals ~right + 1. The chip reuses its adder:
    // it flips the bits of `right` and lets the carry provide the + 1.
    uint8_t flipped = ~right;
    return add(left, flipped, carryIn);
}

CompareResult compare(uint8_t left, uint8_t right) {
    uint8_t difference = left - right;
    return {difference, left >= right};
}

ShiftResult shiftLeft(uint8_t value) { return rotateLeft(value, false); }

ShiftResult shiftRight(uint8_t value) { return rotateRight(value, false); }

ShiftResult rotateLeft(uint8_t value, bool carryIn) {
    uint8_t result = (value << 1) | (carryIn ? 0x01 : 0);
    return {result, (value & 0x80) != 0};
}

ShiftResult rotateRight(uint8_t value, bool carryIn) {
    uint8_t result = (value >> 1) | (carryIn ? 0x80 : 0);
    return {result, (value & 0x01) != 0};
}

}  // namespace alu
