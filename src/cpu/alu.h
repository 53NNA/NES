#pragma once

#include <cstdint>

// The arithmetic logic unit: the part of the CPU that does the math.
//
// These are plain functions. They do not touch registers or memory; the CPU
// decides where the inputs come from and what to do with the results.
namespace alu {

struct AddResult {
    uint8_t value;
    bool carry;     // the unsigned result did not fit in 8 bits
    bool overflow;  // the signed result did not fit in -128..127
};

struct ShiftResult {
    uint8_t value;
    bool carry;  // the bit that was pushed out
};

struct CompareResult {
    uint8_t difference;  // left - right, used only to set Z and N
    bool carry;          // left >= right (unsigned)
};

AddResult add(uint8_t left, uint8_t right, bool carryIn);

// Computes left - right - 1 + carryIn. Carry works as "no borrow needed", so
// programs set it before the first subtraction.
AddResult subtract(uint8_t left, uint8_t right, bool carryIn);

CompareResult compare(uint8_t left, uint8_t right);

ShiftResult shiftLeft(uint8_t value);
ShiftResult shiftRight(uint8_t value);

// Rotates go through the carry flag: carryIn fills the empty bit.
ShiftResult rotateLeft(uint8_t value, bool carryIn);
ShiftResult rotateRight(uint8_t value, bool carryIn);

}  // namespace alu
