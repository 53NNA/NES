#include "src/app/frame_timer.h"

#include <gtest/gtest.h>

#include <thread>

using std::chrono::milliseconds;
using std::chrono::steady_clock;

// These only check that it never runs too fast. A busy computer can always make
// it slower.

TEST(FrameTimer, SixtyPicturesTakeAboutASecond) {
    steady_clock::time_point start = steady_clock::now();
    FrameTimer timer;
    for (int i = 0; i < 60; i++) {
        timer.wait();
    }
    EXPECT_GE(steady_clock::now() - start, milliseconds(990));
}

TEST(FrameTimer, DoesNotRushAfterALongPause) {
    FrameTimer timer;
    std::this_thread::sleep_for(milliseconds(300));
    timer.wait();
    steady_clock::time_point start = steady_clock::now();
    for (int i = 0; i < 6; i++) {
        timer.wait();
    }
    EXPECT_GE(steady_clock::now() - start, milliseconds(80));
}
