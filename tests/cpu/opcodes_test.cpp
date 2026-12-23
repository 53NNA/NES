#include "src/cpu/opcodes.h"

#include <gtest/gtest.h>

void expectOpcode(uint8_t byte, Instruction instruction, AddressingMode mode, int cycles,
                  bool pageCrossAddsCycle) {
    const Opcode& opcode = decode(byte);
    EXPECT_EQ(opcode.instruction, instruction) << "opcode " << int(byte);
    EXPECT_EQ(opcode.mode, mode) << "opcode " << int(byte);
    EXPECT_EQ(opcode.cycles, cycles) << "opcode " << int(byte);
    EXPECT_EQ(opcode.pageCrossAddsCycle, pageCrossAddsCycle) << "opcode " << int(byte);
}

TEST(Opcodes, TableIsComplete) {
    int official = 0;
    int jams = 0;
    for (int byte = 0; byte < 256; byte++) {
        const Opcode& opcode = decode(byte);
        EXPECT_GE(opcode.cycles, 2) << "opcode " << byte;
        EXPECT_LE(opcode.cycles, 8) << "opcode " << byte;
        if (opcode.official) {
            official++;
        }
        if (opcode.instruction == Instruction::JAM) {
            jams++;
        }
    }
    EXPECT_EQ(official, 151);
    EXPECT_EQ(jams, 12);
}

TEST(Opcodes, SpotChecks) {
    expectOpcode(0x00, Instruction::BRK, AddressingMode::Implied, 7, false);
    expectOpcode(0x0A, Instruction::ASL, AddressingMode::Accumulator, 2, false);
    expectOpcode(0x6C, Instruction::JMP, AddressingMode::Indirect, 5, false);
    expectOpcode(0xA1, Instruction::LDA, AddressingMode::IndirectX, 6, false);
    expectOpcode(0xB6, Instruction::LDX, AddressingMode::ZeroPageY, 4, false);
    expectOpcode(0xD0, Instruction::BNE, AddressingMode::Relative, 2, false);
    expectOpcode(0xB3, Instruction::LAX, AddressingMode::IndirectY, 5, true);
}

TEST(Opcodes, OnlyReadsPayExtraForCrossingAPage) {
    expectOpcode(0xBD, Instruction::LDA, AddressingMode::AbsoluteX, 4, true);
    expectOpcode(0x9D, Instruction::STA, AddressingMode::AbsoluteX, 5, false);
    expectOpcode(0xFE, Instruction::INC, AddressingMode::AbsoluteX, 7, false);
}
