// Branches, jumps, subroutines, the stack, and a complete small program.

#include "tests/cpu/cpu_fixture.h"

TEST_F(CpuTest, EachBranchTestsItsOwnFlag) {
    struct BranchCase {
        uint8_t opcode;
        Flag flag;
        bool takenWhenSet;
    };
    const std::vector<BranchCase> cases = {
        {0x90, kCarry, false},    {0xB0, kCarry, true},     // BCC, BCS
        {0xD0, kZero, false},     {0xF0, kZero, true},      // BNE, BEQ
        {0x10, kNegative, false}, {0x30, kNegative, true},  // BPL, BMI
        {0x50, kOverflow, false}, {0x70, kOverflow, true},  // BVC, BVS
    };
    for (const BranchCase& c : cases) {
        cpu.reg.setFlag(c.flag, c.takenWhenSet);
        EXPECT_EQ(run({c.opcode, 0x10}), 3) << "opcode " << int(c.opcode);
        EXPECT_EQ(cpu.reg.pc, 0x8012) << "opcode " << int(c.opcode);

        cpu.reg.setFlag(c.flag, !c.takenWhenSet);
        EXPECT_EQ(run({c.opcode, 0x10}), 2) << "opcode " << int(c.opcode);
        EXPECT_EQ(cpu.reg.pc, 0x8002) << "opcode " << int(c.opcode);
    }
}

TEST_F(CpuTest, TakenBranchToAnotherPageCostsTwoExtraCycles) {
    cpu.reg.setFlag(kZero, false);
    EXPECT_EQ(run({0xD0, 0xFC}), 4);  // BNE -4
    EXPECT_EQ(cpu.reg.pc, 0x7FFE);

    cpu.reg.setFlag(kZero, true);
    EXPECT_EQ(run({0xD0, 0xFC}), 2);  // Not taken, so no extra cycles.
}

TEST_F(CpuTest, JumpsSetThePc) {
    EXPECT_EQ(run({0x4C, 0x34, 0x12}), 3);  // JMP $1234
    EXPECT_EQ(cpu.reg.pc, 0x1234);

    writeWord(0x2000, 0x5678);
    EXPECT_EQ(run({0x6C, 0x00, 0x20}), 5);  // JMP ($2000)
    EXPECT_EQ(cpu.reg.pc, 0x5678);
}

TEST_F(CpuTest, SubroutineReturnsToTheNextInstruction) {
    memory.write(0x9000, 0x60);             // RTS
    EXPECT_EQ(run({0x20, 0x00, 0x90}), 6);  // JSR $9000
    EXPECT_EQ(cpu.reg.pc, 0x9000);
    EXPECT_EQ(cpu.reg.sp, 0xFB);
    // The saved address is the last byte of JSR, high byte first.
    EXPECT_EQ(memory.read(0x01FD), 0x80);
    EXPECT_EQ(memory.read(0x01FC), 0x02);

    EXPECT_EQ(cpu.step(), 6);
    EXPECT_EQ(cpu.reg.pc, 0x8003);
    EXPECT_EQ(cpu.reg.sp, 0xFD);
}

TEST_F(CpuTest, PushAndPullA) {
    cpu.reg.a = 0x80;
    EXPECT_EQ(run({0x48}), 3);  // PHA
    EXPECT_EQ(memory.read(0x01FD), 0x80);
    EXPECT_EQ(cpu.reg.sp, 0xFC);

    cpu.reg.a = 0x00;
    EXPECT_EQ(run({0x68}), 4);  // PLA
    EXPECT_EQ(cpu.reg.a, 0x80);
    EXPECT_EQ(cpu.reg.sp, 0xFD);
    expectFlags(false, false, false, true);
}

TEST_F(CpuTest, StackPointerWrapsInsidePageOne) {
    cpu.reg.sp = 0x00;
    cpu.reg.a = 0x42;
    run({0x48});  // PHA
    EXPECT_EQ(memory.read(0x0100), 0x42);
    EXPECT_EQ(cpu.reg.sp, 0xFF);
    run({0x68});  // PLA
    EXPECT_EQ(cpu.reg.sp, 0x00);
}

TEST_F(CpuTest, BreakFlagOnlyExistsOnTheStack) {
    cpu.reg.status = kUnused | kCarry;
    run({0x08});  // PHP
    EXPECT_EQ(memory.read(0x01FD), kUnused | kBreak | kCarry);

    memory.write(0x01FD, 0xFF);
    run({0x28});  // PLP
    EXPECT_FALSE(cpu.reg.flag(kBreak));
    EXPECT_TRUE(cpu.reg.flag(kNegative));

    cpu.reg.sp = 0xFC;
    memory.write(0x01FD, 0x00);
    run({0x28});
    EXPECT_EQ(cpu.reg.status, kUnused);  // This bit always reads as 1.
}

TEST_F(CpuTest, ProgramMultipliesByRepeatedAddition) {
    load({
        0xA9,
        0x00,  //       LDA #0
        0xA2,
        0x06,  //       LDX #6
        0x18,  // loop: CLC
        0x69,
        0x07,  //       ADC #7
        0xCA,  //       DEX
        0xD0,
        0xFA,  //       BNE loop
        0x85,
        0x10,  //       STA $10
    });

    int cycles = 0;
    while (cpu.reg.pc != 0x800C) {
        cycles += cpu.step();
        ASSERT_LT(cycles, 1000) << "the program should have finished by now";
    }

    EXPECT_EQ(memory.read(0x0010), 42);
    // Setup 4, then 6 loops of CLC, ADC, DEX (6) and BNE (3), store 3. The last
    // BNE is not taken, which saves one cycle.
    EXPECT_EQ(cycles, 4 + 6 * 9 - 1 + 3);
}
