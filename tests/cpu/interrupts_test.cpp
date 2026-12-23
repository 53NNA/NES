// Reset, NMI, IRQ and BRK.

#include "tests/cpu/cpu_fixture.h"

class InterruptTest : public CpuTest {
  protected:
    void SetUp() override {
        CpuTest::SetUp();
        writeWord(kNmiVector, 0x9000);
        writeWord(kIrqVector, 0xA000);
        memory.write(0x9000, 0x40);  // Both handlers are just RTI.
        memory.write(0xA000, 0x40);
    }
};

TEST_F(InterruptTest, PowerOnState) {
    EXPECT_EQ(cpu.reg.pc, 0x8000);
    EXPECT_EQ(cpu.reg.sp, 0xFD);
    EXPECT_TRUE(cpu.reg.flag(kInterruptDisable));
}

TEST_F(InterruptTest, ResetKeepsRegistersAndWritesNothing) {
    cpu.reg.a = 0x42;
    cpu.reg.pc = 0x1234;
    memory.write(0x01FD, 0x99);
    EXPECT_EQ(cpu.reset(), 7);
    EXPECT_EQ(cpu.reg.a, 0x42);
    EXPECT_EQ(cpu.reg.pc, 0x8000);
    EXPECT_EQ(cpu.reg.sp, 0xFA);
    EXPECT_EQ(memory.read(0x01FD), 0x99);
}

TEST_F(InterruptTest, NmiSavesStateAndCannotBeIgnored) {
    cpu.reg.pc = 0x1234;
    cpu.reg.status = kUnused | kInterruptDisable | kCarry;
    EXPECT_EQ(cpu.nmi(), 7);
    EXPECT_EQ(cpu.reg.pc, 0x9000);
    EXPECT_EQ(memory.read(0x01FD), 0x12);
    EXPECT_EQ(memory.read(0x01FC), 0x34);
    EXPECT_EQ(memory.read(0x01FB), kUnused | kInterruptDisable | kCarry);  // B is 0
}

TEST_F(InterruptTest, IrqIsIgnoredWhileInterruptDisableIsSet) {
    cpu.reg.setFlag(kInterruptDisable, true);
    EXPECT_EQ(cpu.irq(), 0);
    EXPECT_EQ(cpu.reg.pc, 0x8000);
    EXPECT_EQ(cpu.reg.sp, 0xFD);
}

TEST_F(InterruptTest, IrqRunsHandlerAndRtiRestoresEverything) {
    cpu.reg.pc = 0x1234;
    cpu.reg.status = kUnused | kCarry;
    EXPECT_EQ(cpu.irq(), 7);
    EXPECT_EQ(cpu.reg.pc, 0xA000);
    EXPECT_TRUE(cpu.reg.flag(kInterruptDisable));

    EXPECT_EQ(cpu.step(), 6);  // RTI
    EXPECT_EQ(cpu.reg.pc, 0x1234);
    EXPECT_EQ(cpu.reg.status, kUnused | kCarry);
    EXPECT_EQ(cpu.reg.sp, 0xFD);
}

TEST_F(InterruptTest, NmiCanInterruptAnIrqHandler) {
    cpu.reg.pc = 0x1234;
    cpu.reg.status = kUnused;
    cpu.irq();
    EXPECT_EQ(cpu.reg.pc, 0xA000);

    EXPECT_EQ(cpu.irq(), 0);  // A second IRQ has to wait...
    EXPECT_EQ(cpu.nmi(), 7);  // ...but an NMI does not.
    EXPECT_EQ(cpu.reg.pc, 0x9000);

    cpu.step();  // The NMI handler returns into the IRQ handler,
    EXPECT_EQ(cpu.reg.pc, 0xA000);
    EXPECT_TRUE(cpu.reg.flag(kInterruptDisable));

    cpu.step();  // which returns to the main program.
    EXPECT_EQ(cpu.reg.pc, 0x1234);
    EXPECT_FALSE(cpu.reg.flag(kInterruptDisable));
    EXPECT_EQ(cpu.reg.sp, 0xFD);
}

TEST_F(InterruptTest, BrkSetsBreakFlagAndSkipsAByte) {
    cpu.reg.status = kUnused;
    EXPECT_EQ(run({0x00}), 7);  // BRK
    EXPECT_EQ(cpu.reg.pc, 0xA000);
    EXPECT_EQ(memory.read(0x01FB), kUnused | kBreak);
    cpu.step();  // RTI
    EXPECT_EQ(cpu.reg.pc, 0x8002);
}

TEST_F(InterruptTest, JamStopsTheCpuUntilReset) {
    run({0x02});  // JAM
    EXPECT_TRUE(cpu.jammed());
    uint16_t pc = cpu.reg.pc;

    EXPECT_EQ(cpu.step(), 1);
    EXPECT_EQ(cpu.nmi(), 0);
    cpu.reg.setFlag(kInterruptDisable, false);
    EXPECT_EQ(cpu.irq(), 0);
    EXPECT_EQ(cpu.reg.pc, pc);

    cpu.reset();
    EXPECT_FALSE(cpu.jammed());
    EXPECT_EQ(cpu.reg.pc, 0x8000);
}
