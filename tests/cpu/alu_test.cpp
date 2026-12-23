#include "src/cpu/alu.h"

#include <gtest/gtest.h>

// Checks every possible input against ordinary integer math.
TEST(Alu, AddMatchesIntegerMathForAllInputs) {
    for (int left = 0; left < 256; left++) {
        for (int right = 0; right < 256; right++) {
            for (int carry = 0; carry < 2; carry++) {
                int unsignedSum = left + right + carry;
                int signedSum = static_cast<int8_t>(left) + static_cast<int8_t>(right) + carry;
                alu::AddResult result = alu::add(left, right, carry == 1);
                ASSERT_EQ(result.value, unsignedSum % 256);
                ASSERT_EQ(result.carry, unsignedSum > 255);
                ASSERT_EQ(result.overflow, signedSum < -128 || signedSum > 127);
            }
        }
    }
}

TEST(Alu, SubtractMatchesIntegerMathForAllInputs) {
    for (int left = 0; left < 256; left++) {
        for (int right = 0; right < 256; right++) {
            for (int carry = 0; carry < 2; carry++) {
                int borrow = 1 - carry;
                int difference = left - right - borrow;
                int signedDifference =
                    static_cast<int8_t>(left) - static_cast<int8_t>(right) - borrow;
                alu::AddResult result = alu::subtract(left, right, carry == 1);
                ASSERT_EQ(result.value, (difference + 256) % 256);
                ASSERT_EQ(result.carry, difference >= 0);
                ASSERT_EQ(result.overflow, signedDifference < -128 || signedDifference > 127);
            }
        }
    }
}

TEST(Alu, CompareSetsCarryWhenLeftIsAtLeastRight) {
    EXPECT_TRUE(alu::compare(5, 3).carry);
    EXPECT_TRUE(alu::compare(5, 5).carry);
    EXPECT_FALSE(alu::compare(3, 5).carry);
    EXPECT_EQ(alu::compare(5, 5).difference, 0);
    EXPECT_EQ(alu::compare(3, 5).difference, 0xFE);
}

TEST(Alu, ShiftsFillWithZeroAndReportTheLostBit) {
    EXPECT_EQ(alu::shiftLeft(0x81).value, 0x02);
    EXPECT_TRUE(alu::shiftLeft(0x81).carry);
    EXPECT_FALSE(alu::shiftLeft(0x01).carry);
    EXPECT_EQ(alu::shiftRight(0x81).value, 0x40);
    EXPECT_TRUE(alu::shiftRight(0x81).carry);
    EXPECT_FALSE(alu::shiftRight(0x80).carry);
}

TEST(Alu, RotatesFillWithTheOldCarry) {
    EXPECT_EQ(alu::rotateLeft(0x80, true).value, 0x01);
    EXPECT_TRUE(alu::rotateLeft(0x80, true).carry);
    EXPECT_EQ(alu::rotateLeft(0x01, false).value, 0x02);
    EXPECT_EQ(alu::rotateRight(0x01, true).value, 0x80);
    EXPECT_TRUE(alu::rotateRight(0x01, true).carry);
    EXPECT_EQ(alu::rotateRight(0x80, false).value, 0x40);
}
