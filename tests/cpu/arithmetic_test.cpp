// Arithmetic, logic, shifts, and setting or clearing flags.

#include "tests/cpu/cpu_fixture.h"

TEST_F(CpuTest, AdcAddsWithCarryAndOverflow) {
    cpu.reg.a = 0x7F;
    run({0x69, 0x01});  // ADC #$01: 127 + 1 does not fit in a signed byte
    EXPECT_EQ(cpu.reg.a, 0x80);
    expectFlags(false, false, true, true);

    cpu.reg.a = 0xFF;
    run({0x69, 0x01});
    EXPECT_EQ(cpu.reg.a, 0x00);
    expectFlags(true, true, false, false);

    cpu.reg.a = 0x10;
    run({0x69, 0x01});  // Uses the carry from the previous addition.
    EXPECT_EQ(cpu.reg.a, 0x12);
}

TEST_F(CpuTest, SbcSubtractsWithBorrow) {
    cpu.reg.a = 0x05;
    cpu.reg.setFlag(kCarry, true);
    run({0xE9, 0x03});  // SBC #$03
    EXPECT_EQ(cpu.reg.a, 0x02);
    expectFlags(true, false, false, false);

    run({0xE9, 0x03});
    EXPECT_EQ(cpu.reg.a, 0xFF);
    expectFlags(false, false, false, true);
}

TEST_F(CpuTest, DecimalFlagDoesNotAffectArithmetic) {
    run({0xF8});  // SED
    EXPECT_TRUE(cpu.reg.flag(kDecimal));
    cpu.reg.a = 0x09;
    run({0x69, 0x01});  // Decimal mode would give $10.
    EXPECT_EQ(cpu.reg.a, 0x0A);
    run({0xD8});  // CLD
    EXPECT_FALSE(cpu.reg.flag(kDecimal));
}

TEST_F(CpuTest, ComparesSetFlagsWithoutChangingRegisters) {
    cpu.reg.a = 0x10;
    run({0xC9, 0x10});  // CMP #$10
    expectFlags(true, true, false, false);
    EXPECT_EQ(cpu.reg.a, 0x10);

    cpu.reg.x = 0x10;
    run({0xE0, 0x11});  // CPX #$11
    expectFlags(false, false, false, true);

    cpu.reg.y = 0x10;
    run({0xC0, 0x0F});  // CPY #$0F
    expectFlags(true, false, false, false);
}

TEST_F(CpuTest, LogicWorksBitByBit) {
    cpu.reg.a = 0b11001100;
    run({0x29, 0b10101010});  // AND
    EXPECT_EQ(cpu.reg.a, 0b10001000);
    expectFlags(false, false, false, true);
    run({0x09, 0b00000001});  // ORA
    EXPECT_EQ(cpu.reg.a, 0b10001001);
    run({0x49, 0b10001001});  // EOR
    EXPECT_EQ(cpu.reg.a, 0);
    expectFlags(false, true, false, false);
}

TEST_F(CpuTest, BitCopiesTheTopBitsIntoTheFlags) {
    memory.write(0x0010, 0xC0);
    cpu.reg.a = 0x01;
    run({0x24, 0x10});  // BIT $10
    expectFlags(false, true, true, true);
    EXPECT_EQ(cpu.reg.a, 0x01);
}

TEST_F(CpuTest, IncrementAndDecrementWrapAndKeepCarry) {
    memory.write(0x0010, 0xFF);
    EXPECT_EQ(run({0xE6, 0x10}), 5);  // INC $10
    EXPECT_EQ(memory.read(0x0010), 0x00);
    expectFlags(false, true, false, false);
    run({0xC6, 0x10});  // DEC $10
    EXPECT_EQ(memory.read(0x0010), 0xFF);
    expectFlags(false, false, false, true);

    cpu.reg.x = 0xFF;
    run({0xE8});  // INX
    EXPECT_EQ(cpu.reg.x, 0x00);
    run({0xCA});  // DEX
    EXPECT_EQ(cpu.reg.x, 0xFF);
    cpu.reg.y = 0xFF;
    run({0xC8});  // INY
    EXPECT_EQ(cpu.reg.y, 0x00);
    run({0x88});  // DEY
    EXPECT_EQ(cpu.reg.y, 0xFF);
}

TEST_F(CpuTest, ShiftsWorkOnTheAccumulator) {
    cpu.reg.a = 0x81;
    EXPECT_EQ(run({0x0A}), 2);  // ASL A
    EXPECT_EQ(cpu.reg.a, 0x02);
    expectFlags(true, false, false, false);
    run({0x2A});  // ROL A pulls the carry in
    EXPECT_EQ(cpu.reg.a, 0x05);
    run({0x4A});  // LSR A
    EXPECT_EQ(cpu.reg.a, 0x02);
    expectFlags(true, false, false, false);
    run({0x6A});  // ROR A pulls the carry in
    EXPECT_EQ(cpu.reg.a, 0x81);
    expectFlags(false, false, false, true);
}

TEST_F(CpuTest, ShiftsWorkOnMemory) {
    cpu.reg.a = 0x55;
    cpu.reg.x = 0x01;
    memory.write(0x1235, 0x80);
    EXPECT_EQ(run({0x1E, 0x34, 0x12}), 7);  // ASL $1234,X
    EXPECT_EQ(memory.read(0x1235), 0x00);
    expectFlags(true, true, false, false);
    EXPECT_EQ(cpu.reg.a, 0x55);
}

TEST_F(CpuTest, FlagInstructions) {
    run({0x38});  // SEC
    EXPECT_TRUE(cpu.reg.flag(kCarry));
    run({0x18});  // CLC
    EXPECT_FALSE(cpu.reg.flag(kCarry));
    run({0x58});  // CLI
    EXPECT_FALSE(cpu.reg.flag(kInterruptDisable));
    run({0x78});  // SEI
    EXPECT_TRUE(cpu.reg.flag(kInterruptDisable));
    cpu.reg.setFlag(kOverflow, true);
    run({0xB8});  // CLV
    EXPECT_FALSE(cpu.reg.flag(kOverflow));
}
