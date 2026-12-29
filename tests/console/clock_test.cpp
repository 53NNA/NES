#include "src/console/clock.h"

#include <gtest/gtest.h>

#include "src/console/clocked_bus.h"
#include "src/mapper/nrom.h"
#include "src/memory/flat_memory.h"
#include "tests/mapper/test_cartridge.h"

class ClockTest : public ::testing::Test {
  protected:
    Nrom mapper{makeCartridge(1, 1)};
    Ppu ppu{mapper};
    InterruptLines interrupts;
    Clock clock{ppu, interrupts};
    FlatMemory memory;
    ClockedBus bus{memory, clock};
};

TEST_F(ClockTest, PpuRunsThreeDotsPerCycle) {
    clock.runUntil(10);
    EXPECT_EQ(clock.cycles(), 10u);
    EXPECT_EQ(ppu.timing().dot(), 30);
    clock.runUntil(5);  // Already past that.
    EXPECT_EQ(clock.cycles(), 10u);
}

TEST_F(ClockTest, EachBusAccessTakesOneCycle) {
    bus.write(0x1234, 0x42);
    EXPECT_EQ(clock.cycles(), 1u);
    EXPECT_EQ(bus.read(0x1234), 0x42);
    EXPECT_EQ(clock.cycles(), 2u);
    EXPECT_EQ(ppu.timing().dot(), 6);
}

TEST_F(ClockTest, PassesTheNmiOnOnce) {
    ppu.write(0x2000, 0x80);
    clock.runUntil(241 * 341 / 3);
    EXPECT_FALSE(interrupts.takeNmi());
    clock.runUntil(clock.cycles() + 2);
    EXPECT_TRUE(interrupts.takeNmi());
    clock.runUntil(clock.cycles() + 100);
    EXPECT_FALSE(interrupts.takeNmi());
}

TEST_F(ClockTest, KnowsWhenAnNmiCameInTheLastCycle) {
    ppu.write(0x2000, 0x80);
    while (!interrupts.nmiPending()) {
        EXPECT_FALSE(clock.nmiJustArrived());
        clock.runUntil(clock.cycles() + 1);
    }
    EXPECT_TRUE(clock.nmiJustArrived());
    clock.runUntil(clock.cycles() + 1);
    EXPECT_FALSE(clock.nmiJustArrived());
    EXPECT_TRUE(interrupts.nmiPending());
}

// What happens if a program reads the status right when vertical blank starts.
// One dot more or less makes a difference, as it does on the real chip.
TEST(ClockedBus, ReadingTheStatusCanCancelTheNmi) {
    struct Case {
        int dotsAfterStart;
        bool seesFlag;
        bool getsNmi;
    };
    for (const Case& c : {Case{-2, false, true}, Case{-1, false, false}, Case{0, true, false},
                          Case{1, true, false}, Case{2, true, true}}) {
        Nrom mapper(makeCartridge(1, 1));
        Ppu ppu(mapper);
        InterruptLines interrupts;
        Clock clock(ppu, interrupts);
        ClockedBus bus(ppu, clock);
        ppu.write(0x2000, 0x80);

        // Go to 2 dots before the read, using whole cycles at the end.
        int startOfRead = 241 * 341 + 1 + c.dotsAfterStart - 2;
        for (int i = 0; i < startOfRead % 3; i++) {
            ppu.tick();
        }
        clock.runUntil(startOfRead / 3);

        EXPECT_EQ((bus.read(0x2002) & 0x80) != 0, c.seesFlag) << c.dotsAfterStart;
        clock.runUntil(clock.cycles() + 3);
        EXPECT_EQ(interrupts.takeNmi(), c.getsNmi) << c.dotsAfterStart;
    }
}
