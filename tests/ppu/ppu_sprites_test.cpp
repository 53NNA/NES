#include "tests/ppu/ppu_drawing_fixture.h"

namespace {

// Bits of a sprite's attribute byte
constexpr int kBehind = 0x20;
constexpr int kFlipX = 0x40;
constexpr int kFlipY = 0x80;

// Color entries: sprites use 16-31, with 4 for each palette.
constexpr int kSpriteColors = 16;

}  // namespace

TEST_F(PpuDrawingTest, SpriteAppearsExactlyWhereItShould) {
    makeSolidTile(1, 1);
    setSprite(5, 100, 50, 1, 0);
    draw(0, kSpritesOn);
    for (int y = 0; y < 240; y++) {
        for (int x = 0; x < 256; x++) {
            bool inside = x >= 100 && x < 108 && y >= 50 && y < 58;
            ASSERT_EQ(pixel(x, y), inside ? kSpriteColors + 1 : kBackdrop) << x << ", " << y;
        }
    }
}

TEST_F(PpuDrawingTest, SpritesHaveFourPalettes) {
    makeSolidTile(1, 3);
    for (int palette = 0; palette < 4; palette++) {
        setSprite(palette, palette * 20, 50, 1, palette);
    }
    draw(0, kSpritesOn);
    for (int palette = 0; palette < 4; palette++) {
        EXPECT_EQ(pixel(palette * 20, 50), kSpriteColors + palette * 4 + 3);
    }
}

TEST_F(PpuDrawingTest, SpritesCanBeFlipped) {
    setTileRow(1, 0, 0x80, 0);  // a single pixel, at the top left
    setSprite(0, 10, 50, 1, 0);
    setSprite(1, 30, 50, 1, kFlipX);
    setSprite(2, 50, 50, 1, kFlipY);
    setSprite(3, 70, 50, 1, kFlipX | kFlipY);
    draw(0, kSpritesOn);
    int count = 0;
    for (int y = 0; y < 240; y++) {
        for (int x = 0; x < 256; x++) {
            count += pixel(x, y) != kBackdrop;
        }
    }
    EXPECT_EQ(count, 4);
    EXPECT_EQ(pixel(10, 50), kSpriteColors + 1);
    EXPECT_EQ(pixel(30 + 7, 50), kSpriteColors + 1);
    EXPECT_EQ(pixel(50, 50 + 7), kSpriteColors + 1);
    EXPECT_EQ(pixel(70 + 7, 50 + 7), kSpriteColors + 1);
}

TEST_F(PpuDrawingTest, ControlBit3ChoosesTheSpritePatternTable) {
    makeSolidTile(1, 1);
    makeSolidTile(256 + 1, 2);
    setSprite(0, 10, 50, 1, 0);
    draw(0x00, kSpritesOn);
    EXPECT_EQ(pixel(10, 50), kSpriteColors + 1);
    setSprite(0, 10, 50, 1, 0);
    draw(0x08, kSpritesOn);
    EXPECT_EQ(pixel(10, 50), kSpriteColors + 2);
}

TEST_F(PpuDrawingTest, TallSpritesUseTwoTiles) {
    makeSolidTile(2, 1);
    makeSolidTile(3, 2);
    makeSolidTile(256 + 2, 3);
    makeSolidTile(256 + 3, 1);
    setSprite(0, 10, 50, 2, 0);
    setSprite(1, 30, 50, 3, 0);  // An odd number means the second pattern table.
    setSprite(2, 50, 50, 2, kFlipY);
    draw(0x20, kSpritesOn);

    EXPECT_EQ(pixel(10, 49), kBackdrop);
    EXPECT_EQ(pixel(10, 50), kSpriteColors + 1);
    EXPECT_EQ(pixel(10, 57), kSpriteColors + 1);
    EXPECT_EQ(pixel(10, 58), kSpriteColors + 2);
    EXPECT_EQ(pixel(10, 65), kSpriteColors + 2);
    EXPECT_EQ(pixel(10, 66), kBackdrop);

    EXPECT_EQ(pixel(30, 50), kSpriteColors + 3);
    EXPECT_EQ(pixel(30, 58), kSpriteColors + 1);

    EXPECT_EQ(pixel(50, 50), kSpriteColors + 2);  // The halves swap too.
    EXPECT_EQ(pixel(50, 58), kSpriteColors + 1);
}

TEST_F(PpuDrawingTest, TheSizeCanChangeWhileTheSpritesStayTheSame) {
    makeSolidTile(2, 1);
    makeSolidTile(3, 2);
    setSprite(0, 10, 50, 2, 0);
    draw(0x00, kSpritesOn);
    EXPECT_EQ(pixel(10, 58), kBackdrop);
    draw(0x20, kSpritesOn);
    EXPECT_EQ(pixel(10, 58), kSpriteColors + 2);
    draw(0x00, kSpritesOn);
    EXPECT_EQ(pixel(10, 58), kBackdrop);
}

TEST_F(PpuDrawingTest, EarlierSpritesAreInFront) {
    makeSolidTile(1, 1);
    makeSolidTile(2, 2);
    setSprite(3, 100, 50, 1, 0);
    setSprite(4, 104, 50, 2, 0);
    draw(0, kSpritesOn);
    EXPECT_EQ(pixel(104, 50), kSpriteColors + 1);
    EXPECT_EQ(pixel(108, 50), kSpriteColors + 2);
}

TEST_F(PpuDrawingTest, SpritesCanBeBehindTheBackground) {
    makeSolidTile(1, 1);
    makeSolidTile(2, 2);
    poke(0x2000 + 6 * 32 + 10, 1);  // at (80, 48)
    setSprite(0, 76, 48, 2, kBehind);
    draw(0, kBackgroundOn | kSpritesOn);
    EXPECT_EQ(pixel(76, 48), kSpriteColors + 2);  // The background is empty here.
    EXPECT_EQ(pixel(80, 48), 1);

    setSprite(0, 76, 48, 2, 0);
    draw(0, kBackgroundOn | kSpritesOn);
    EXPECT_EQ(pixel(80, 48), kSpriteColors + 2);
}

// A quirk that games use on purpose: the sprites are compared with each other
// first, and only the winner is compared with the background.
TEST_F(PpuDrawingTest, SpriteBehindTheBackgroundStillHidesLaterSprites) {
    makeSolidTile(1, 1);
    makeSolidTile(2, 2);
    poke(0x2000 + 6 * 32 + 10, 1);
    setSprite(0, 80, 48, 2, kBehind);
    setSprite(1, 80, 48, 2, 0);
    draw(0, kBackgroundOn | kSpritesOn);
    EXPECT_EQ(pixel(80, 48), 1);
}

TEST_F(PpuDrawingTest, OnlyEightSpritesFitOnALine) {
    makeSolidTile(1, 1);
    for (int i = 0; i < 9; i++) {
        setSprite(i, i * 10, 50, 1, 0);
    }
    draw(0, kSpritesOn);
    EXPECT_EQ(pixel(70, 50), kSpriteColors + 1);
    EXPECT_EQ(pixel(80, 50), kBackdrop);
    EXPECT_EQ(ppu.read(0x2002) & 0x20, 0x20);
}

TEST_F(PpuDrawingTest, EightSpritesDoNotSetTheOverflowFlag) {
    makeSolidTile(1, 1);
    for (int i = 0; i < 8; i++) {
        setSprite(i, i * 10, 50, 1, 0);
    }
    setSprite(8, 80, 58, 1, 0);  // on the lines just below
    draw(0, kSpritesOn);
    EXPECT_EQ(ppu.read(0x2002) & 0x20, 0);
    EXPECT_EQ(pixel(80, 58), kSpriteColors + 1);
}

TEST_F(PpuDrawingTest, NoSpritesOnTheFirstLine) {
    makeSolidTile(1, 1);
    setSprite(0, 10, 1, 1, 0);  // Y = 0 is the highest place on the screen.
    draw(0, kSpritesOn);
    EXPECT_EQ(pixel(10, 0), kBackdrop);
    EXPECT_EQ(pixel(10, 1), kSpriteColors + 1);
}

TEST_F(PpuDrawingTest, SpritesAreCutOffAtTheRightEdge) {
    makeSolidTile(1, 1);
    setSprite(0, 252, 50, 1, 0);
    draw(0, kSpritesOn);
    EXPECT_EQ(pixel(255, 50), kSpriteColors + 1);
    EXPECT_EQ(pixel(0, 50), kBackdrop);
    EXPECT_EQ(pixel(0, 51), kBackdrop);
}

TEST_F(PpuDrawingTest, SpritesCanBeHiddenInTheFirstEightColumns) {
    makeSolidTile(1, 1);
    setSprite(0, 4, 50, 1, 0);
    draw(0, 0x10);
    EXPECT_EQ(pixel(7, 50), kBackdrop);
    EXPECT_EQ(pixel(8, 50), kSpriteColors + 1);
}

TEST_F(PpuDrawingTest, DrawingSetsTheSpriteAddressBackToZero) {
    draw(0, kSpritesOn);
    ppu.write(0x2003, 0x40);
    runPicture();
    ppu.write(0x2004, 0x77);
    EXPECT_EQ(ppu.spriteMemory().at(0x00), 0x77);
    EXPECT_NE(ppu.spriteMemory().at(0x40), 0x77);
}
