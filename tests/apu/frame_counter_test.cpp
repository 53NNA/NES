#include "src/apu/frame_counter.h"

#include <gtest/gtest.h>

#include <vector>

namespace {

struct Steps {
    std::vector<int> quarters;
    std::vector<int> halves;
};

// Notes in which cycles the steps happen.
Steps run(FrameCounter& counter, int cycles) {
    Steps steps;
    for (int cycle = 1; cycle <= cycles; cycle++) {
        FrameClocks clocks = counter.tick();
        if (clocks.quarter) {
            steps.quarters.push_back(cycle);
        }
        if (clocks.half) {
            steps.halves.push_back(cycle);
        }
    }
    return steps;
}

}  // namespace

TEST(FrameCounter, FourSteps) {
    FrameCounter counter;
    Steps steps = run(counter, 29830 + 7457);
    EXPECT_EQ(steps.quarters, (std::vector<int>{7457, 14913, 22371, 29829, 29830 + 7457}));
    EXPECT_EQ(steps.halves, (std::vector<int>{14913, 29829}));
}

TEST(FrameCounter, FiveStepsStartWithAnExtraOne) {
    FrameCounter counter;
    counter.write(0x80, false);
    Steps steps = run(counter, 3 + 37282 + 7457);
    EXPECT_EQ(steps.quarters,
              (std::vector<int>{3, 3 + 7457, 3 + 14913, 3 + 22371, 3 + 37281, 3 + 37282 + 7457}));
    EXPECT_EQ(steps.halves, (std::vector<int>{3, 3 + 14913, 3 + 37281}));
    EXPECT_FALSE(counter.irqRequested());
}

TEST(FrameCounter, WritingRestartsItAfter3Or4Cycles) {
    for (bool odd : {false, true}) {
        FrameCounter counter;
        run(counter, 5000);
        counter.write(0x00, odd);
        EXPECT_EQ(run(counter, 8000).quarters, std::vector<int>{(odd ? 4 : 3) + 7457});
    }
}

TEST(FrameCounter, InterruptsAtTheEndOfFourSteps) {
    FrameCounter counter;
    run(counter, 29827);
    EXPECT_FALSE(counter.irqRequested());
    for (int i = 0; i < 3; i++) {  // For 3 cycles, clearing does not help for long.
        run(counter, 1);
        EXPECT_TRUE(counter.irqRequested()) << i;
        counter.clearIrq();
        EXPECT_FALSE(counter.irqRequested()) << i;
    }
    run(counter, 1);
    EXPECT_FALSE(counter.irqRequested());
}

TEST(FrameCounter, InterruptCanBeDisabled) {
    FrameCounter counter;
    run(counter, 29830);
    EXPECT_TRUE(counter.irqRequested());
    counter.write(0x40, false);
    EXPECT_FALSE(counter.irqRequested());
    run(counter, 100000);
    EXPECT_FALSE(counter.irqRequested());
}

TEST(FrameCounter, ResetKeepsTheSettings) {
    FrameCounter counter;
    counter.write(0x40, false);
    run(counter, 5000);
    counter.reset();
    EXPECT_EQ(run(counter, 30000).quarters, (std::vector<int>{7457, 14913, 22371, 29829}));
    EXPECT_FALSE(counter.irqRequested());
}
