#include "src/cpu/registers.h"

#include <gtest/gtest.h>

TEST(Registers, SettingOneFlagLeavesTheOthersAlone) {
    Registers reg;
    reg.status = 0;
    reg.setFlag(kCarry, true);
    reg.setFlag(kNegative, true);
    EXPECT_EQ(reg.status, 0x81);

    reg.setFlag(kCarry, false);
    EXPECT_EQ(reg.status, 0x80);
    EXPECT_FALSE(reg.flag(kCarry));
    EXPECT_TRUE(reg.flag(kNegative));
}

TEST(Registers, ZeroAndNegativeFollowTheResult) {
    Registers reg;

    reg.setZeroAndNegative(0x00);
    EXPECT_TRUE(reg.flag(kZero));
    EXPECT_FALSE(reg.flag(kNegative));

    reg.setZeroAndNegative(0x7F);
    EXPECT_FALSE(reg.flag(kZero));
    EXPECT_FALSE(reg.flag(kNegative));

    reg.setZeroAndNegative(0x80);
    EXPECT_FALSE(reg.flag(kZero));
    EXPECT_TRUE(reg.flag(kNegative));
}
