#include "src/console/interrupt_lines.h"

#include <gtest/gtest.h>

TEST(InterruptLines, NothingIsRequestedAtFirst) {
    InterruptLines lines;
    EXPECT_FALSE(lines.takeNmi());
    EXPECT_FALSE(lines.irqRequested());
}

TEST(InterruptLines, NmiCountsOncePerSwitchOn) {
    InterruptLines lines;
    lines.setNmi(true);
    EXPECT_TRUE(lines.takeNmi());
    EXPECT_FALSE(lines.takeNmi());

    lines.setNmi(true);  // It was already on.
    EXPECT_FALSE(lines.takeNmi());

    lines.setNmi(false);
    EXPECT_FALSE(lines.takeNmi());
    lines.setNmi(true);
    EXPECT_TRUE(lines.takeNmi());
}

TEST(InterruptLines, NmiIsRememberedAfterTheLineGoesOff) {
    InterruptLines lines;
    lines.setNmi(true);
    lines.setNmi(false);
    EXPECT_TRUE(lines.takeNmi());
}

TEST(InterruptLines, IrqStaysOnUntilEveryDeviceLetsGo) {
    InterruptLines lines;
    lines.setIrq(IrqSource::ApuFrameCounter, true);
    lines.setIrq(IrqSource::Mapper, true);
    EXPECT_TRUE(lines.irqRequested());
    EXPECT_TRUE(lines.irqRequested());  // Asking does not clear it.

    lines.setIrq(IrqSource::ApuFrameCounter, false);
    EXPECT_TRUE(lines.irqRequested());
    lines.setIrq(IrqSource::ApuSamples, false);  // It was not on.
    EXPECT_TRUE(lines.irqRequested());
    lines.setIrq(IrqSource::Mapper, false);
    EXPECT_FALSE(lines.irqRequested());
}
