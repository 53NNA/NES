// Loads, stores and copies between registers.

#include "tests/cpu/cpu_fixture.h"

TEST_F(CpuTest, LoadsSetRegisterAndFlags) {
    EXPECT_EQ(run({0xA9, 0x42}), 2);  // LDA #$42
    EXPECT_EQ(cpu.reg.a, 0x42);
    expectFlags(false, false, false, false);

    run({0xA2, 0x00});  // LDX #$00
    EXPECT_EQ(cpu.reg.x, 0x00);
    expectFlags(false, true, false, false);

    run({0xA0, 0x80});  // LDY #$80
    EXPECT_EQ(cpu.reg.y, 0x80);
    expectFlags(false, false, false, true);
}

TEST_F(CpuTest, LoadTakesOneMoreCycleWhenCrossingAPage) {
    memory.write(0x12FF, 0x11);
    memory.write(0x1300, 0x22);
    cpu.reg.x = 0x0F;
    EXPECT_EQ(run({0xBD, 0xF0, 0x12}), 4);  // LDA $12F0,X
    EXPECT_EQ(cpu.reg.a, 0x11);
    cpu.reg.x = 0x10;
    EXPECT_EQ(run({0xBD, 0xF0, 0x12}), 5);
    EXPECT_EQ(cpu.reg.a, 0x22);
}

TEST_F(CpuTest, StoresWriteMemoryAndKeepFlags) {
    cpu.reg.a = 0x00;
    cpu.reg.x = 0x80;
    cpu.reg.y = 0x33;
    memory.write(0x0010, 0xFF);
    uint8_t before = cpu.reg.status;

    EXPECT_EQ(run({0x85, 0x10}), 3);        // STA $10
    EXPECT_EQ(run({0x8E, 0x34, 0x12}), 4);  // STX $1234
    EXPECT_EQ(run({0x84, 0x11}), 3);        // STY $11

    EXPECT_EQ(memory.read(0x0010), 0x00);
    EXPECT_EQ(memory.read(0x1234), 0x80);
    EXPECT_EQ(memory.read(0x0011), 0x33);
    EXPECT_EQ(cpu.reg.status, before);
}

TEST_F(CpuTest, StoreAlwaysTakesTheExtraCycle) {
    cpu.reg.x = 0x00;
    EXPECT_EQ(run({0x9D, 0xF0, 0x12}), 5);  // STA $12F0,X
    cpu.reg.x = 0x10;
    EXPECT_EQ(run({0x9D, 0xF0, 0x12}), 5);
}

TEST_F(CpuTest, TransfersCopyAndSetFlags) {
    cpu.reg.a = 0x80;
    run({0xAA});  // TAX
    EXPECT_EQ(cpu.reg.x, 0x80);
    expectFlags(false, false, false, true);
    run({0xA8});  // TAY
    EXPECT_EQ(cpu.reg.y, 0x80);

    cpu.reg.x = 0x00;
    run({0x8A});  // TXA
    EXPECT_EQ(cpu.reg.a, 0x00);
    expectFlags(false, true, false, false);

    cpu.reg.y = 0x12;
    run({0x98});  // TYA
    EXPECT_EQ(cpu.reg.a, 0x12);

    cpu.reg.sp = 0x90;
    run({0xBA});  // TSX
    EXPECT_EQ(cpu.reg.x, 0x90);
    expectFlags(false, false, false, true);
}

TEST_F(CpuTest, TxsKeepsFlags) {
    cpu.reg.x = 0x00;
    uint8_t before = cpu.reg.status;
    run({0x9A});  // TXS
    EXPECT_EQ(cpu.reg.sp, 0x00);
    EXPECT_EQ(cpu.reg.status, before);
}
