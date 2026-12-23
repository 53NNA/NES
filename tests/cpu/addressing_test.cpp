#include "src/cpu/addressing.h"

#include <gtest/gtest.h>

#include "src/memory/flat_memory.h"

// The operand bytes of a pretend instruction start at $8000.
class AddressingTest : public ::testing::Test {
  protected:
    void SetUp() override { reg.pc = 0x8000; }

    void setOperandBytes(uint8_t first, uint8_t second = 0) {
        memory.write(0x8000, first);
        memory.write(0x8001, second);
    }

    Operand resolve(AddressingMode mode) { return resolveOperand(mode, reg, memory); }

    FlatMemory memory;
    Registers reg;
};

TEST_F(AddressingTest, ImpliedAndAccumulatorUseNoBytes) {
    resolve(AddressingMode::Implied);
    resolve(AddressingMode::Accumulator);
    EXPECT_EQ(reg.pc, 0x8000);
}

TEST_F(AddressingTest, ImmediatePointsAtTheOperandByte) {
    EXPECT_EQ(resolve(AddressingMode::Immediate).address, 0x8000);
    EXPECT_EQ(reg.pc, 0x8001);
}

TEST_F(AddressingTest, ZeroPage) {
    setOperandBytes(0x42);
    EXPECT_EQ(resolve(AddressingMode::ZeroPage).address, 0x0042);
    EXPECT_EQ(reg.pc, 0x8001);
}

TEST_F(AddressingTest, ZeroPageIndexesWrapInsidePageZero) {
    setOperandBytes(0xF0, 0xF0);
    reg.x = 0x20;
    reg.y = 0x30;
    EXPECT_EQ(resolve(AddressingMode::ZeroPageX).address, 0x0010);
    EXPECT_EQ(resolve(AddressingMode::ZeroPageY).address, 0x0020);
}

TEST_F(AddressingTest, AbsoluteIsLittleEndian) {
    setOperandBytes(0x34, 0x12);
    EXPECT_EQ(resolve(AddressingMode::Absolute).address, 0x1234);
    EXPECT_EQ(reg.pc, 0x8002);
}

TEST_F(AddressingTest, AbsoluteXReportsPageCrossing) {
    setOperandBytes(0xF0, 0x12);
    reg.x = 0x0F;
    Operand samePage = resolve(AddressingMode::AbsoluteX);
    EXPECT_EQ(samePage.address, 0x12FF);
    EXPECT_FALSE(samePage.pageCrossed);

    reg.pc = 0x8000;
    reg.x = 0x10;
    Operand nextPage = resolve(AddressingMode::AbsoluteX);
    EXPECT_EQ(nextPage.address, 0x1300);
    EXPECT_TRUE(nextPage.pageCrossed);
}

TEST_F(AddressingTest, AbsoluteYWrapsAtTheEndOfMemory) {
    setOperandBytes(0xFF, 0xFF);
    reg.y = 1;
    Operand operand = resolve(AddressingMode::AbsoluteY);
    EXPECT_EQ(operand.address, 0x0000);
    EXPECT_TRUE(operand.pageCrossed);
}

TEST_F(AddressingTest, RelativeCountsFromTheNextInstruction) {
    setOperandBytes(0x10);
    Operand forward = resolve(AddressingMode::Relative);
    EXPECT_EQ(forward.address, 0x8011);
    EXPECT_FALSE(forward.pageCrossed);

    reg.pc = 0x8000;
    setOperandBytes(0xFE);  // -2
    Operand backward = resolve(AddressingMode::Relative);
    EXPECT_EQ(backward.address, 0x7FFF);
    EXPECT_TRUE(backward.pageCrossed);
}

TEST_F(AddressingTest, IndirectReadsTheTargetFromMemory) {
    setOperandBytes(0x20, 0x10);
    memory.write(0x1020, 0x78);
    memory.write(0x1021, 0x56);
    EXPECT_EQ(resolve(AddressingMode::Indirect).address, 0x5678);
}

TEST_F(AddressingTest, IndirectHasThePageWrapBug) {
    setOperandBytes(0xFF, 0x10);
    memory.write(0x10FF, 0x78);
    memory.write(0x1000, 0x56);  // used by the chip
    memory.write(0x1100, 0x99);  // where a bug-free chip would look
    EXPECT_EQ(resolve(AddressingMode::Indirect).address, 0x5678);
}

TEST_F(AddressingTest, IndirectXAddsXBeforeReadingThePointer) {
    setOperandBytes(0xF0);
    reg.x = 0x0F;  // The pointer is at $FF, so its high byte wraps to $00.
    memory.write(0x00FF, 0x34);
    memory.write(0x0000, 0x12);
    EXPECT_EQ(resolve(AddressingMode::IndirectX).address, 0x1234);
}

TEST_F(AddressingTest, IndirectYAddsYAfterReadingThePointer) {
    setOperandBytes(0x40);
    reg.y = 0x10;
    memory.write(0x0040, 0xF8);
    memory.write(0x0041, 0x12);
    Operand operand = resolve(AddressingMode::IndirectY);
    EXPECT_EQ(operand.address, 0x1308);
    EXPECT_TRUE(operand.pageCrossed);
}

TEST_F(AddressingTest, ReadWordCrossesPages) {
    memory.write(0x10FF, 0x34);
    memory.write(0x1100, 0x12);
    EXPECT_EQ(readWord(memory, 0x10FF), 0x1234);
}
