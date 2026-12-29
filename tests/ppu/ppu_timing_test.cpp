#include "src/ppu/ppu_timing.h"

#include <gtest/gtest.h>

namespace {

// Runs to the start of the next frame and returns how many dots that took.
int runFrame(PpuTiming& timing, bool drawing) {
    uint64_t frame = timing.frame();
    int dots = 0;
    while (timing.frame() == frame) {
        timing.advance(drawing);
        dots++;
    }
    return dots;
}

}  // namespace

TEST(PpuTiming, VisitsEveryDotOfEveryLineInOrder) {
    PpuTiming timing;
    for (int scanline = 0; scanline < 262; scanline++) {
        for (int dot = 0; dot < 341; dot++) {
            ASSERT_TRUE(timing.isAt(scanline, dot)) << scanline << ", " << dot;
            timing.advance(false);
        }
    }
    EXPECT_TRUE(timing.isAt(0, 0));
    EXPECT_EQ(timing.frame(), 1u);
}

TEST(PpuTiming, EverySecondFrameIsShorterWhileDrawing) {
    PpuTiming timing;
    EXPECT_EQ(runFrame(timing, true), 341 * 262);
    EXPECT_EQ(runFrame(timing, true), 341 * 262 - 1);
    EXPECT_EQ(runFrame(timing, true), 341 * 262);
    EXPECT_EQ(runFrame(timing, true), 341 * 262 - 1);
}

TEST(PpuTiming, DecidesAtDot337WhetherToSkip) {
    for (int lastDotWithoutDrawing : {336, 337}) {
        PpuTiming timing;
        runFrame(timing, false);  // The next one is odd.
        while (!timing.isAt(261, lastDotWithoutDrawing)) {
            timing.advance(false);
        }
        timing.advance(lastDotWithoutDrawing == 337 ? false : true);
        int dots = 1 + runFrame(timing, true);
        int withoutSkipping = 341 - lastDotWithoutDrawing;
        bool skips = lastDotWithoutDrawing == 336;
        EXPECT_EQ(dots, skips ? withoutSkipping - 1 : withoutSkipping);
    }
}

TEST(PpuTiming, FramesHaveTheSameLengthWhenNotDrawing) {
    PpuTiming timing;
    for (int i = 0; i < 4; i++) {
        EXPECT_EQ(runFrame(timing, false), 341 * 262);
    }
}

TEST(PpuTiming, KnowsTheKindsOfLines) {
    PpuTiming timing;
    for (int scanline = 0; scanline < 262; scanline++) {
        EXPECT_EQ(timing.isPictureLine(), scanline < 240) << scanline;
        EXPECT_EQ(timing.isPreparationLine(), scanline == 261) << scanline;
        for (int dot = 0; dot < 341; dot++) {
            timing.advance(false);
        }
    }
}
