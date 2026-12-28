// Opcodes the chip's makers never documented.

#include "tests/cpu/cpu_fixture.h"

TEST_F(CpuTest, LaxLoadsAAndX) {
    memory.write(0x0010, 0x80);
    EXPECT_EQ(run({0xA7, 0x10}), 3);
    EXPECT_EQ(cpu.reg.a, 0x80);
    EXPECT_EQ(cpu.reg.x, 0x80);
    expectFlags(false, false, false, true);
}

TEST_F(CpuTest, SaxStoresAAndX) {
    cpu.reg.a = 0xF0;
    cpu.reg.x = 0x3C;
    run({0x87, 0x10});
    EXPECT_EQ(memory.read(0x0010), 0x30);
}

TEST_F(CpuTest, SloShiftsLeftThenOrs) {
    memory.write(0x0010, 0x81);
    cpu.reg.a = 0x40;
    EXPECT_EQ(run({0x07, 0x10}), 5);
    EXPECT_EQ(memory.read(0x0010), 0x02);
    EXPECT_EQ(cpu.reg.a, 0x42);
    expectFlags(true, false, false, false);
}

TEST_F(CpuTest, RlaRotatesLeftThenAnds) {
    memory.write(0x0010, 0x81);
    cpu.reg.a = 0x03;
    cpu.reg.setFlag(kCarry, true);
    run({0x27, 0x10});
    EXPECT_EQ(memory.read(0x0010), 0x03);
    EXPECT_EQ(cpu.reg.a, 0x03);
    expectFlags(true, false, false, false);
}

TEST_F(CpuTest, SreShiftsRightThenXors) {
    memory.write(0x0010, 0x03);
    cpu.reg.a = 0x01;
    run({0x47, 0x10});
    EXPECT_EQ(memory.read(0x0010), 0x01);
    EXPECT_EQ(cpu.reg.a, 0x00);
    expectFlags(true, true, false, false);
}

TEST_F(CpuTest, RraRotatesRightThenAddsWithTheNewCarry) {
    memory.write(0x0010, 0x03);
    cpu.reg.a = 0x10;
    run({0x67, 0x10});
    EXPECT_EQ(memory.read(0x0010), 0x01);
    EXPECT_EQ(cpu.reg.a, 0x12);  // $10 + $01 + the bit rotated out
    expectFlags(false, false, false, false);
}

TEST_F(CpuTest, DcpDecrementsThenCompares) {
    memory.write(0x0010, 0x43);
    cpu.reg.a = 0x42;
    run({0xC7, 0x10});
    EXPECT_EQ(memory.read(0x0010), 0x42);
    expectFlags(true, true, false, false);
}

TEST_F(CpuTest, IscIncrementsThenSubtracts) {
    memory.write(0x0010, 0x01);
    cpu.reg.a = 0x05;
    cpu.reg.setFlag(kCarry, true);
    run({0xE7, 0x10});
    EXPECT_EQ(memory.read(0x0010), 0x02);
    EXPECT_EQ(cpu.reg.a, 0x03);
}

TEST_F(CpuTest, ImmediateOnlyOpcodes) {
    cpu.reg.a = 0xFF;
    run({0x0B, 0x80});  // ANC
    EXPECT_EQ(cpu.reg.a, 0x80);
    expectFlags(true, false, false, true);

    cpu.reg.a = 0xFF;
    run({0x4B, 0x03});  // ALR
    EXPECT_EQ(cpu.reg.a, 0x01);
    EXPECT_TRUE(cpu.reg.flag(kCarry));

    cpu.reg.a = 0xFF;
    cpu.reg.setFlag(kCarry, false);
    run({0x6B, 0x80});  // ARR
    EXPECT_EQ(cpu.reg.a, 0x40);
    expectFlags(true, false, true, false);

    cpu.reg.a = 0x0F;
    cpu.reg.x = 0x3C;
    run({0xCB, 0x02});  // SBX
    EXPECT_EQ(cpu.reg.x, 0x0A);
    EXPECT_TRUE(cpu.reg.flag(kCarry));
}

TEST_F(CpuTest, LasLoadsAXAndStackPointer) {
    cpu.reg.sp = 0xF0;
    memory.write(0x1234, 0x3C);
    run({0xBB, 0x34, 0x12});
    EXPECT_EQ(cpu.reg.a, 0x30);
    EXPECT_EQ(cpu.reg.x, 0x30);
    EXPECT_EQ(cpu.reg.sp, 0x30);
}

TEST_F(CpuTest, XaaUsesEeAsTheUnpredictableBits) {
    cpu.reg.a = 0x00;
    cpu.reg.x = 0xF0;
    run({0x8B, 0xFF});  // XAA
    EXPECT_EQ(cpu.reg.a, 0xE0);
}

TEST_F(CpuTest, LxaLoadsAAndX) {
    cpu.reg.a = 0x00;
    run({0xAB, 0xFF});
    EXPECT_EQ(cpu.reg.a, 0xFF);
    EXPECT_EQ(cpu.reg.x, 0xFF);
    expectFlags(false, false, false, true);
}

TEST_F(CpuTest, HighByteLeaksIntoUnreliableStores) {
    cpu.reg.x = 0xFF;
    cpu.reg.y = 0x01;
    run({0x9E, 0x00, 0x12});  // SHX $1200,Y stores X & $13
    EXPECT_EQ(memory.read(0x1201), 0x13);

    cpu.reg.x = 0x11;
    run({0x9E, 0xFF, 0x12});  // Crosses a page: the stored value becomes the page
    EXPECT_EQ(memory.read(0x1100), 0x11);
    EXPECT_EQ(memory.read(0x1300), 0x00);

    cpu.reg.y = 0xFF;
    cpu.reg.x = 0x01;
    run({0x9C, 0x00, 0x12});  // SHY $1200,X
    EXPECT_EQ(memory.read(0x1201), 0x13);

    cpu.reg.a = 0x0F;
    cpu.reg.x = 0xF3;
    cpu.reg.y = 0x02;
    run({0x9F, 0x00, 0x12});  // SHA $1200,Y stores A & X & $13
    EXPECT_EQ(memory.read(0x1202), 0x03);

    cpu.reg.y = 0x03;
    run({0x9B, 0x00, 0x12});  // TAS does the same and sets SP to A & X
    EXPECT_EQ(memory.read(0x1203), 0x03);
    EXPECT_EQ(cpu.reg.sp, 0x03);
}

TEST_F(CpuTest, UndocumentedNopsSkipTheirOperand) {
    uint8_t before = cpu.reg.status;
    EXPECT_EQ(run({0x80, 0xFF}), 2);
    EXPECT_EQ(cpu.reg.pc, 0x8002);

    cpu.reg.x = 0x10;
    EXPECT_EQ(run({0x1C, 0xF8, 0x12}), 5);  // Even a NOP pays for a page cross.
    EXPECT_EQ(cpu.reg.pc, 0x8003);
    EXPECT_EQ(cpu.reg.status, before);
}
