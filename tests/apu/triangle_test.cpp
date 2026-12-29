#include "src/apu/triangle.h"

#include <gtest/gtest.h>

namespace {

Triangle playing(int linear, int period) {
    Triangle triangle;
    triangle.length().setEnabled(true);
    triangle.write(0, linear);
    triangle.write(2, period & 0xFF);
    triangle.write(3, period >> 8);
    triangle.length().applyWrites();
    triangle.clockLinearCounter();
    return triangle;
}

bool moves(Triangle& triangle) {
    int before = triangle.output();
    for (int i = 0; i < 100; i++) {
        triangle.tick();
        if (triangle.output() != before) {
            return true;
        }
    }
    return false;
}

}  // namespace

TEST(Triangle, GoesDownAndUpInSteps) {
    Triangle triangle = playing(0xFF, 0x123);
    triangle.tick();  // The first step starts right away.
    for (int step = 1; step < 65; step++) {
        int position = step % 32;
        int expected = position < 16 ? 15 - position : position - 16;
        for (int i = 0; i <= 0x123; i++) {
            ASSERT_EQ(triangle.output(), expected) << "step " << step;
            triangle.tick();
        }
    }
}

TEST(Triangle, LinearCounterStopsIt) {
    Triangle triangle = playing(3, 5);
    for (int i = 0; i < 3; i++) {
        EXPECT_TRUE(moves(triangle)) << i;
        triangle.clockLinearCounter();
    }
    EXPECT_FALSE(moves(triangle));
}

TEST(Triangle, ControlBitKeepsTheLinearCounterGoing) {
    Triangle triangle = playing(0x80 | 3, 5);
    for (int i = 0; i < 20; i++) {
        triangle.clockLinearCounter();
        triangle.clockLength();
    }
    EXPECT_TRUE(moves(triangle));
}

TEST(Triangle, LengthCounterStopsItWithoutAJump) {
    Triangle triangle = playing(0x7F, 5);
    for (int i = 0; i < 40; i++) {
        triangle.tick();
    }
    int before = triangle.output();
    EXPECT_NE(before, 0);
    triangle.length().setEnabled(false);
    EXPECT_FALSE(moves(triangle));
    EXPECT_EQ(triangle.output(), before);
}
