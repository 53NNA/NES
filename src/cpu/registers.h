#pragma once

#include <cstdint>

// Each flag is one bit of the status register:
//
//   bit:   7 6 5 4 3 2 1 0
//   flag:  N V U B D I Z C
enum Flag : uint8_t {
    kCarry = 1 << 0,             // C: an addition overflowed 8 bits, or a bit was shifted out
    kZero = 1 << 1,              // Z: the last result was 0
    kInterruptDisable = 1 << 2,  // I: ignore IRQs (NMIs still get through)
    kDecimal = 1 << 3,           // D: can be set, but the NES chip ignores it in arithmetic
    kBreak = 1 << 4,             // B: only exists in copies of the status pushed to the stack
    kUnused = 1 << 5,            // U: not a real flag, always reads as 1
    kOverflow = 1 << 6,          // V: a signed addition gave a result outside -128..127
    kNegative = 1 << 7,          // N: bit 7 of the last result (the sign bit)
};

// All of the CPU's internal storage. Everything else lives in memory.
struct Registers {
    uint8_t a = 0;                                 // accumulator: where arithmetic happens
    uint8_t x = 0;                                 // index register
    uint8_t y = 0;                                 // index register
    uint8_t sp = 0;                                // stack pointer: low byte of $0100-$01FF
    uint8_t status = kUnused | kInterruptDisable;  // the flags above
    uint16_t pc = 0;                               // program counter: next byte to fetch

    bool flag(Flag flag) const { return (status & flag) != 0; }
    void setFlag(Flag flag, bool on) { status = on ? status | flag : status & ~flag; }

    // Most instructions finish by setting Z and N from their result.
    void setZeroAndNegative(uint8_t result) {
        setFlag(kZero, result == 0);
        setFlag(kNegative, (result & 0x80) != 0);
    }
};
