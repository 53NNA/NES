#pragma once

#include <cstdint>

#include "src/cpu/registers.h"
#include "src/memory/bus.h"

// The ways an instruction can say where its data is. The example shows how each
// one is written in assembly.
enum class AddressingMode {
    Implied,      // CLC          no operand
    Accumulator,  // ASL A        works on register A
    Immediate,    // LDA #$10     the operand byte is the data
    ZeroPage,     // LDA $10      address $0010: one byte, so shorter and faster
    ZeroPageX,    // LDA $10,X    $0010 + X, staying inside page zero
    ZeroPageY,    // LDX $10,Y    $0010 + Y, staying inside page zero
    Relative,     // BNE label    signed distance from the next instruction
    Absolute,     // LDA $1234    full 16-bit address
    AbsoluteX,    // LDA $1234,X  $1234 + X
    AbsoluteY,    // LDA $1234,Y  $1234 + Y
    Indirect,     // JMP ($1234)  the target address is stored at $1234
    IndirectX,    // LDA ($10,X)  the address is stored at $10 + X in page zero
    IndirectY,    // LDA ($10),Y  the address stored at $10, plus Y
};

struct Operand {
    uint16_t address = 0;

    // True when adding an index or branch distance changed the high byte of the
    // address. The CPU needs an extra cycle to correct it.
    bool pageCrossed = false;
};

// Reads the operand bytes at PC, moves PC past them, and works out the address
// the instruction will use. Implied and Accumulator have no address.
Operand resolveOperand(AddressingMode mode, Registers& reg, Bus& bus);

// Reads a 16-bit address stored low byte first (little-endian).
uint16_t readWord(Bus& bus, uint16_t address);
