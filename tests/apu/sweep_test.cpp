#include "src/apu/sweep.h"

#include <gtest/gtest.h>

TEST(Sweep, AddsAFractionOfThePeriod) {
    for (int shift = 1; shift < 8; shift++) {
        Sweep sweep(true);
        sweep.write(0x80 | shift);
        EXPECT_EQ(sweep.clock(0x200), 0x200 + (0x200 >> shift)) << "shift " << shift;
    }
}

TEST(Sweep, ThePulseChannelsSubtractDifferently) {
    Sweep first(true);
    Sweep second(false);
    first.write(0x89);
    second.write(0x89);
    EXPECT_EQ(first.clock(0x200), 0x0FF);
    EXPECT_EQ(second.clock(0x200), 0x100);
}

TEST(Sweep, WaitsBetweenChanges) {
    Sweep sweep(false);
    sweep.write(0xA1);  // every 3rd clock
    int period = 100;
    period = sweep.clock(period);  // The very first clock changes it at once.
    EXPECT_EQ(period, 150);
    period = sweep.clock(period);
    period = sweep.clock(period);
    EXPECT_EQ(period, 150);
    period = sweep.clock(period);
    EXPECT_EQ(period, 225);
}

TEST(Sweep, DoesNothingWhenDisabledOrWithoutAShift) {
    Sweep sweep(true);
    sweep.write(0x01);
    EXPECT_EQ(sweep.clock(0x200), 0x200);
    sweep.write(0x88);
    EXPECT_EQ(sweep.clock(0x200), 0x200);
}

TEST(Sweep, MutesNotesOutOfRange) {
    Sweep sweep(true);
    sweep.write(0x08);  // Going up, so the target is never too long.
    EXPECT_TRUE(sweep.mutes(7));
    EXPECT_FALSE(sweep.mutes(8));
    EXPECT_FALSE(sweep.mutes(0x7FF));

    sweep.write(0x01);                 // Disabled, but its target still counts.
    EXPECT_FALSE(sweep.mutes(0x555));  // 0x555 + 0x2AA = 0x7FF
    EXPECT_TRUE(sweep.mutes(0x556));

    sweep.write(0x81);
    EXPECT_EQ(sweep.clock(0x556), 0x556);  // A muted channel keeps its period.
}
