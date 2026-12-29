#include "src/apu/length_counter.h"

#include <gtest/gtest.h>

namespace {

LengthCounter playing(int index) {
    LengthCounter length;
    length.setEnabled(true);
    length.load(index);
    length.applyWrites();
    return length;
}

int clocksUntilSilent(LengthCounter& length) {
    int clocks = 0;
    while (length.active() && clocks < 1000) {
        length.clock();
        length.applyWrites();
        clocks++;
    }
    return clocks;
}

}  // namespace

TEST(LengthCounter, TableOfLengths) {
    // From the NESdev wiki
    int expected[32] = {10, 254, 20, 2,  40, 4,  80, 6,  160, 8,  60, 10, 14, 12, 26, 14,
                        12, 16,  24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30};
    for (int i = 0; i < 32; i++) {
        LengthCounter length = playing(i);
        EXPECT_EQ(clocksUntilSilent(length), expected[i]) << "index " << i;
    }
}

TEST(LengthCounter, SwitchedOffIsSilentAtOnceAndIgnoresNewSounds) {
    LengthCounter length = playing(0);
    length.setEnabled(false);
    EXPECT_FALSE(length.active());
    length.load(0);
    length.applyWrites();
    length.setEnabled(true);
    EXPECT_FALSE(length.active());
}

TEST(LengthCounter, HaltedDoesNotCount) {
    LengthCounter length = playing(3);  // length 2
    length.setHalted(true);
    length.applyWrites();
    EXPECT_EQ(clocksUntilSilent(length), 1000);
    length.setHalted(false);
    length.applyWrites();
    EXPECT_EQ(clocksUntilSilent(length), 2);
}

TEST(LengthCounter, HaltingInTheSameCycleIsTooLate) {
    LengthCounter length = playing(3);
    length.setHalted(true);
    length.clock();
    length.applyWrites();
    length.setHalted(false);
    length.applyWrites();
    EXPECT_EQ(clocksUntilSilent(length), 1);
}

TEST(LengthCounter, NewSoundIsIgnoredWhileCounting) {
    LengthCounter length = playing(3);
    length.load(1);
    length.clock();
    length.applyWrites();
    EXPECT_EQ(clocksUntilSilent(length), 1);

    // At 0 it does not count, so then the new sound does start.
    length.load(3);
    length.clock();
    length.applyWrites();
    EXPECT_EQ(clocksUntilSilent(length), 2);
}
