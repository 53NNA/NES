#include "tests/ppu/ppu_drawing_fixture.h"

TEST_F(PpuDrawingTest, EmptyScreenShowsTheBackdrop) {
    draw(0, kBackgroundOn);
    for (int y = 0; y < 240; y++) {
        for (int x = 0; x < 256; x++) {
            ASSERT_EQ(pixel(x, y), kBackdrop) << x << ", " << y;
        }
    }
}

TEST_F(PpuDrawingTest, EveryTileAppearsInItsPlace) {
    // Two tiles in an irregular pattern across the whole screen.
    makeSolidTile(1, 1);
    makeSolidTile(2, 2);
    auto tileAt = [](int column, int row) { return (column * 7 + row * 3) % 5 % 3; };
    for (int row = 0; row < 30; row++) {
        for (int column = 0; column < 32; column++) {
            poke(0x2000 + row * 32 + column, tileAt(column, row));
        }
    }
    draw(0, kBackgroundOn);
    for (int y = 0; y < 240; y++) {
        for (int x = 0; x < 256; x++) {
            int tile = tileAt(x / 8, y / 8);
            ASSERT_EQ(pixel(x, y), tile == 0 ? kBackdrop : tile) << x << ", " << y;
        }
    }
}

TEST_F(PpuDrawingTest, PixelsInATileCombineBothBits) {
    setTileRow(1, 0, 0b10100000, 0b01100000);  // colors 1, 2, 3, 0...
    setTileRow(1, 7, 0b00000001, 0b00000001);  // color 3 at the far end
    poke(0x2000, 1);
    draw(0, kBackgroundOn);
    EXPECT_EQ(pixel(0, 0), 1);
    EXPECT_EQ(pixel(1, 0), 2);
    EXPECT_EQ(pixel(2, 0), 3);
    EXPECT_EQ(pixel(3, 0), kBackdrop);
    EXPECT_EQ(pixel(7, 7), 3);
    EXPECT_EQ(pixel(6, 7), kBackdrop);
}

TEST_F(PpuDrawingTest, EachBlockOfTwoByTwoTilesHasItsOwnPalette) {
    makeSolidTile(1, 1);
    for (int i = 0; i < 960; i++) {
        poke(0x2000 + i, 1);
    }
    auto paletteAt = [](int blockX, int blockY) { return (blockX + blockY * 3) % 4; };
    for (int row = 0; row < 8; row++) {
        for (int column = 0; column < 8; column++) {
            int x = column * 2;
            int y = row * 2;
            poke(0x23C0 + row * 8 + column, paletteAt(x, y) | paletteAt(x + 1, y) << 2 |
                                                paletteAt(x, y + 1) << 4 |
                                                paletteAt(x + 1, y + 1) << 6);
        }
    }
    draw(0, kBackgroundOn);
    for (int y = 0; y < 240; y++) {
        for (int x = 0; x < 256; x++) {
            ASSERT_EQ(pixel(x, y), paletteAt(x / 16, y / 16) * 4 + 1) << x << ", " << y;
        }
    }
}

TEST_F(PpuDrawingTest, ControlBit4ChoosesTheSecondPatternTable) {
    makeSolidTile(1, 1);
    makeSolidTile(256 + 1, 2);
    poke(0x2000, 1);
    draw(0x00, kBackgroundOn);
    EXPECT_EQ(pixel(0, 0), 1);
    draw(0x10, kBackgroundOn);
    EXPECT_EQ(pixel(0, 0), 2);
}

TEST_F(PpuDrawingTest, ScrollsByPixelsAcrossNametables) {
    // One tile on each of the two screens that vertical mirroring provides.
    makeSolidTile(1, 1);
    makeSolidTile(2, 2);
    poke(0x2000 + 3 * 32 + 5, 1);  // screen 0, at (40, 24)
    poke(0x2400 + 3 * 32 + 5, 2);  // screen 1, at (40, 24)

    for (int scrollX : {0, 1, 7, 8, 35, 47, 48, 200, 255}) {
        for (int scrollY : {0, 1, 7, 8, 27, 100, 239}) {
            draw(0, kBackgroundOn, scrollX, scrollY);
            for (int y = 0; y < 240; y++) {
                for (int x = 0; x < 256; x++) {
                    int worldX = x + scrollX;
                    int worldY = (y + scrollY) % 240;  // The screen below is the same.
                    bool isTile = worldX % 256 / 8 == 5 && worldY / 8 == 3;
                    int expected = !isTile ? kBackdrop : worldX < 256 ? 1 : 2;
                    ASSERT_EQ(pixel(x, y), expected)
                        << "scroll " << scrollX << ", " << scrollY << " pixel " << x << ", " << y;
                }
            }
        }
    }
}

TEST_F(PpuDrawingTest, ControlChoosesTheNametable) {
    makeSolidTile(1, 1);
    poke(0x2400, 1);
    draw(0, kBackgroundOn);
    EXPECT_EQ(pixel(0, 0), kBackdrop);
    draw(1, kBackgroundOn);
    EXPECT_EQ(pixel(0, 0), 1);
}

TEST_F(PpuDrawingTest, ScrollCanChangeInTheMiddleOfThePicture) {
    // How games keep a status bar in place while the level scrolls.
    makeSolidTile(1, 1);
    for (int row = 0; row < 30; row++) {
        poke(0x2000 + row * 32 + 10, 1);  // a vertical bar at x = 80
    }
    draw(0, kBackgroundOn);
    while (!ppu.timing().isAt(100, 0)) {
        ppu.tick();
    }
    ppu.write(0x2005, 16);
    ppu.write(0x2005, 0);
    runPicture();
    EXPECT_EQ(pixel(80, 100), 1);  // The new X counts from the next line on.
    EXPECT_EQ(pixel(80, 101), kBackdrop);
    EXPECT_EQ(pixel(64, 101), 1);
    EXPECT_EQ(pixel(64, 239), 1);
}

TEST_F(PpuDrawingTest, FirstEightColumnsCanBeHidden) {
    makeSolidTile(1, 1);
    poke(0x2000, 1);
    poke(0x2001, 1);
    draw(0, 0x08);
    EXPECT_EQ(pixel(0, 0), kBackdrop);
    EXPECT_EQ(pixel(7, 0), kBackdrop);
    EXPECT_EQ(pixel(8, 0), 1);
}

TEST_F(PpuDrawingTest, GrayscaleKeepsOnlyTheBrightness) {
    makeSolidTile(1, 1);
    poke(0x3F01, 0x2A);
    poke(0x2000, 1);
    draw(0, kBackgroundOn | 0x01);
    EXPECT_EQ(pixel(0, 0), 0x20);
}

TEST_F(PpuDrawingTest, SwitchedOffShowsTheBackdropOrTheChosenColor) {
    poke(0x2000, 0);  // Leaves the address in the nametables.
    draw(0, 0);
    EXPECT_EQ(pixel(100, 100), kBackdrop);

    ppu.write(0x2006, 0x3F);
    ppu.write(0x2006, 0x05);
    runPicture();
    EXPECT_EQ(pixel(100, 100), 5);
}

TEST_F(PpuDrawingTest, CountsFinishedPictures) {
    uint64_t before = ppu.finishedPictures();
    runPicture();
    EXPECT_EQ(ppu.finishedPictures(), before + 1);
    EXPECT_TRUE(ppu.timing().isAt(240, 0));
}
