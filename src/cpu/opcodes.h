#pragma once

#include <cstdint>

#include "src/cpu/addressing.h"

// What an instruction does, without saying where its data comes from.
// clang-format off
enum class Instruction {
    // Load and store
    LDA, LDX, LDY, STA, STX, STY,
    // Copy between registers
    TAX, TAY, TXA, TYA, TSX, TXS,
    // Stack
    PHA, PHP, PLA, PLP,
    // Logic
    AND, ORA, EOR, BIT,
    // Arithmetic
    ADC, SBC, CMP, CPX, CPY,
    // Add or subtract one
    INC, INX, INY, DEC, DEX, DEY,
    // Shift and rotate
    ASL, LSR, ROL, ROR,
    // Jumps and subroutines
    JMP, JSR, RTS,
    // Branches
    BCC, BCS, BEQ, BNE, BMI, BPL, BVC, BVS,
    // Set and clear flags
    CLC, CLD, CLI, CLV, SEC, SED, SEI,
    // System
    BRK, RTI, NOP,

    // Undocumented: a memory change followed by an operation on A
    SLO, RLA, SRE, RRA, DCP, ISC,
    // Undocumented: load and store combinations
    LAX, SAX, LAS,
    // Undocumented: immediate operand only
    ANC, ALR, ARR, SBX,
    // Undocumented: unreliable on real chips
    XAA, LXA, SHA, SHX, SHY, TAS,
    // Undocumented: freezes the CPU
    JAM,
};
// clang-format on

struct Opcode {
    Instruction instruction;
    AddressingMode mode;
    int cycles;               // before any extra cycles
    bool pageCrossAddsCycle;  // one more cycle if the address crossed a page
    bool official;            // documented by the chip's makers
};

// Looks up what an opcode byte means.
const Opcode& decode(uint8_t opcode);
