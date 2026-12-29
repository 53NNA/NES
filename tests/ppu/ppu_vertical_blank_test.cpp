// Vertical blank: the pause between two pictures, and the NMI that announces it.

#include <gtest/gtest.h>

#include "src/mapper/nrom.h"
#include "src/ppu/ppu.h"
#include "tests/mapper/test_cartridge.h"

class VerticalBlankTest : public ::testing::Test {
  protected:
    void runTo(int scanline, int dot) {
        do {
            ppu.tick();
        } while (!ppu.timing().isAt(scanline, dot));
    }

    bool readFlag() { return (ppu.read(0x2002) & 0x80) != 0; }

    Nrom mapper{makeCartridge(1, 1)};
    Ppu ppu{mapper};
};

TEST_F(VerticalBlankTest, StartsAtLine241Dot1) {
    runTo(240, 340);
    EXPECT_FALSE(readFlag());
    runTo(241, 1);
    EXPECT_TRUE(readFlag());
}

TEST_F(VerticalBlankTest, EndsAtLine261Dot1) {
    runTo(261, 0);
    EXPECT_TRUE(readFlag());

    runTo(261, 1);  // of the next frame
    EXPECT_FALSE(readFlag());
}

TEST_F(VerticalBlankTest, ReadingClearsTheFlag) {
    runTo(245, 0);
    EXPECT_TRUE(readFlag());
    EXPECT_FALSE(readFlag());
}

TEST_F(VerticalBlankTest, ReadingJustBeforeItStartsMissesIt) {
    ppu.write(0x2000, 0x80);
    runTo(241, 0);
    EXPECT_FALSE(readFlag());
    runTo(245, 0);
    EXPECT_FALSE(ppu.nmiRequested());
    EXPECT_FALSE(readFlag());

    runTo(241, 1);  // The next one is normal.
    EXPECT_TRUE(ppu.nmiRequested());
    EXPECT_TRUE(readFlag());
}

TEST_F(VerticalBlankTest, NmiIsRequestedOnlyDuringVerticalBlank) {
    ppu.write(0x2000, 0x80);
    runTo(241, 0);
    EXPECT_FALSE(ppu.nmiRequested());
    runTo(241, 1);
    EXPECT_TRUE(ppu.nmiRequested());
    runTo(261, 0);
    EXPECT_TRUE(ppu.nmiRequested());
    runTo(261, 1);
    EXPECT_FALSE(ppu.nmiRequested());
}

TEST_F(VerticalBlankTest, NmiFollowsTheControlBit) {
    runTo(241, 1);
    EXPECT_FALSE(ppu.nmiRequested());
    ppu.write(0x2000, 0x80);
    EXPECT_TRUE(ppu.nmiRequested());
    ppu.write(0x2000, 0x00);
    EXPECT_FALSE(ppu.nmiRequested());
}

TEST_F(VerticalBlankTest, ReadingTheStatusEndsTheNmiRequest) {
    ppu.write(0x2000, 0x80);
    runTo(241, 1);
    ppu.read(0x2002);
    EXPECT_FALSE(ppu.nmiRequested());
}

TEST_F(VerticalBlankTest, ResetForgetsTheSettings) {
    ppu.write(0x2000, 0x80);
    runTo(241, 1);
    ppu.reset();
    EXPECT_FALSE(ppu.nmiRequested());
}
