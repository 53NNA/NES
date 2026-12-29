#include "src/ppu/scroll_registers.h"

#include <gtest/gtest.h>

namespace {

// Sets the current position directly, the way a program would through $2006.
void setPosition(ScrollRegisters& scroll, uint16_t position) {
    scroll.resetWriteOrder();
    scroll.writeAddress(position >> 8);
    scroll.writeAddress(position & 0xFF);
}

// Sets the scroll position as games do, and starts a frame with it.
void startFrame(ScrollRegisters& scroll, int nametable, int x, int y) {
    scroll.resetWriteOrder();
    scroll.writeControl(nametable);
    scroll.writeScroll(x);
    scroll.writeScroll(y);
    scroll.copyHorizontal();
    scroll.copyVertical();
}

}  // namespace

TEST(ScrollRegisters, AddressTakesTwoWritesHighByteFirst) {
    ScrollRegisters scroll;
    scroll.writeAddress(0x21);
    EXPECT_EQ(scroll.address(), 0x0000);  // Not until the second write.
    scroll.writeAddress(0x08);
    EXPECT_EQ(scroll.address(), 0x2108);
}

TEST(ScrollRegisters, AddressHasFourteenBits) {
    ScrollRegisters scroll;
    setPosition(scroll, 0xFFFF);
    EXPECT_EQ(scroll.address(), 0x3FFF);
}

TEST(ScrollRegisters, AddressMovesAndWraps) {
    ScrollRegisters scroll;
    setPosition(scroll, 0x2000);
    scroll.addToAddress(1);
    EXPECT_EQ(scroll.address(), 0x2001);
    scroll.addToAddress(32);
    EXPECT_EQ(scroll.address(), 0x2021);
    setPosition(scroll, 0x3FFF);
    scroll.addToAddress(1);
    EXPECT_EQ(scroll.address(), 0x0000);
}

TEST(ScrollRegisters, ResettingTheOrderStartsAgainWithTheHighByte) {
    ScrollRegisters scroll;
    scroll.writeAddress(0x3F);
    scroll.resetWriteOrder();
    scroll.writeAddress(0x21);
    scroll.writeAddress(0x08);
    EXPECT_EQ(scroll.address(), 0x2108);
}

// The example from the "PPU scrolling" page on the NESdev wiki.
TEST(ScrollRegisters, FollowsTheNesdevExample) {
    ScrollRegisters scroll;
    scroll.writeControl(0x00);
    scroll.resetWriteOrder();
    scroll.writeScroll(0x7D);
    EXPECT_EQ(scroll.fineX(), 5);
    scroll.writeScroll(0x5E);
    scroll.copyHorizontal();
    scroll.copyVertical();
    EXPECT_EQ(scroll.address(), 0x616F & 0x3FFF);
    EXPECT_EQ(scroll.fineY(), 6);

    scroll.writeAddress(0x3D);
    scroll.writeAddress(0xF0);
    EXPECT_EQ(scroll.address(), 0x3DF0);
    EXPECT_EQ(scroll.fineX(), 5);
}

TEST(ScrollRegisters, EveryScrollPositionPointsAtTheRightTile) {
    ScrollRegisters scroll;
    for (int nametable = 0; nametable < 4; nametable++) {
        for (int y = 0; y < 240; y++) {
            for (int x = 0; x < 256; x++) {
                startFrame(scroll, nametable, x, y);
                ASSERT_EQ(scroll.tileAddress(), 0x2000 + nametable * 0x400 + (y / 8) * 32 + x / 8);
                ASSERT_EQ(scroll.attributeAddress(),
                          0x23C0 + nametable * 0x400 + (y / 32) * 8 + x / 32);
                ASSERT_EQ(scroll.attributeShift(), (x / 16 % 2) * 2 + (y / 16 % 2) * 4);
                ASSERT_EQ(scroll.fineX(), x % 8);
                ASSERT_EQ(scroll.fineY(), y % 8);
            }
        }
    }
}

TEST(ScrollRegisters, MovingRightWrapsIntoTheNextNametable) {
    ScrollRegisters scroll;
    startFrame(scroll, 0, 0, 0);
    for (int column = 0; column < 32; column++) {
        ASSERT_EQ(scroll.tileAddress(), 0x2000 + column);
        scroll.moveRightOneTile();
    }
    EXPECT_EQ(scroll.tileAddress(), 0x2400);
    for (int column = 0; column < 32; column++) {
        scroll.moveRightOneTile();
    }
    EXPECT_EQ(scroll.tileAddress(), 0x2000);
}

TEST(ScrollRegisters, MovingDownWrapsIntoTheNametableBelow) {
    ScrollRegisters scroll;
    startFrame(scroll, 0, 0, 0);
    for (int line = 0; line < 240; line++) {
        ASSERT_EQ(scroll.tileAddress(), 0x2000 + line / 8 * 32);
        ASSERT_EQ(scroll.fineY(), line % 8);
        scroll.moveDownOnePixel();
    }
    EXPECT_EQ(scroll.tileAddress(), 0x2800);
    EXPECT_EQ(scroll.fineY(), 0);
}

TEST(ScrollRegisters, MovingDownPastRow31StaysInTheSameNametable) {
    ScrollRegisters scroll;
    startFrame(scroll, 0, 0, 255);  // Row 31 is made of colors, not tiles.
    EXPECT_EQ(scroll.tileAddress(), 0x23E0);
    scroll.moveDownOnePixel();
    EXPECT_EQ(scroll.tileAddress(), 0x2000);
}

TEST(ScrollRegisters, CopiesOnlyTheirOwnHalf) {
    ScrollRegisters scroll;
    startFrame(scroll, 0, 0, 0);
    scroll.writeControl(3);
    scroll.writeScroll(80);   // column 10
    scroll.writeScroll(163);  // row 20, pixel row 3

    scroll.copyHorizontal();
    EXPECT_EQ(scroll.tileAddress(), 0x2400 + 10);
    EXPECT_EQ(scroll.fineY(), 0);

    scroll.copyVertical();
    EXPECT_EQ(scroll.tileAddress(), 0x2C00 + 20 * 32 + 10);
    EXPECT_EQ(scroll.fineY(), 3);
}
