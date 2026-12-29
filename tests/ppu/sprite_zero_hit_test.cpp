#include "tests/ppu/ppu_drawing_fixture.h"

class SpriteZeroHitTest : public PpuDrawingTest {
  protected:
    void SetUp() override {
        PpuDrawingTest::SetUp();
        makeSolidTile(1, 1);
        for (int i = 0; i < 960; i++) {
            poke(0x2000 + i, 1);  // Fill the whole background.
        }
    }

    bool hit() { return (ppu.read(0x2002) & 0x40) != 0; }

    static constexpr uint8_t kEverythingOn = kBackgroundOn | kSpritesOn;
};

TEST_F(SpriteZeroHitTest, HappensWhenTheFirstPixelIsDrawn) {
    setSprite(0, 100, 50, 1, 0);
    draw(0, kEverythingOn);
    runTo(50, 100);  // Pixel 100 is drawn at dot 101.
    EXPECT_FALSE(hit());
    ppu.tick();
    EXPECT_TRUE(hit());
}

TEST_F(SpriteZeroHitTest, StaysUntilTheNextPictureIsPrepared) {
    setSprite(0, 100, 50, 1, 0);
    draw(0, kEverythingOn);
    EXPECT_TRUE(hit());
    EXPECT_TRUE(hit());  // Unlike vertical blank, reading does not clear it.
    runTo(261, 0);
    EXPECT_TRUE(hit());
    ppu.tick();
    EXPECT_FALSE(hit());
}

TEST_F(SpriteZeroHitTest, OnlyTheFirstSpriteCounts) {
    setSprite(1, 100, 50, 1, 0);
    draw(0, kEverythingOn);
    EXPECT_FALSE(hit());
}

TEST_F(SpriteZeroHitTest, PriorityDoesNotMatter) {
    setSprite(0, 100, 50, 1, 0x20);  // behind the background
    draw(0, kEverythingOn);
    EXPECT_TRUE(hit());
}

TEST_F(SpriteZeroHitTest, NeedsVisiblePixelsInBoth) {
    setSprite(0, 100, 50, 2, 0);  // Tile 2 is empty.
    draw(0, kEverythingOn);
    EXPECT_FALSE(hit());

    for (int i = 0; i < 960; i++) {
        poke(0x2000 + i, 0);
    }
    setSprite(0, 100, 50, 1, 0);
    draw(0, kEverythingOn);
    EXPECT_FALSE(hit());
}

TEST_F(SpriteZeroHitTest, NeedsBothSwitchedOn) {
    setSprite(0, 100, 50, 1, 0);
    draw(0, kBackgroundOn);
    EXPECT_FALSE(hit());
    draw(0, kSpritesOn);
    EXPECT_FALSE(hit());
}

TEST_F(SpriteZeroHitTest, NeverInTheLastColumn) {
    setSprite(0, 255, 50, 1, 0);
    draw(0, kEverythingOn);
    EXPECT_FALSE(hit());
    setSprite(0, 254, 50, 1, 0);
    draw(0, kEverythingOn);
    EXPECT_TRUE(hit());
}

TEST_F(SpriteZeroHitTest, NeverWhereTheLeftColumnsAreHidden) {
    setSprite(0, 0, 50, 1, 0);
    draw(0, kEverythingOn);
    EXPECT_TRUE(hit());
    for (int hidden : {0x02, 0x04}) {  // Hiding either one is enough.
        setSprite(0, 0, 50, 1, 0);
        draw(0, kEverythingOn & ~hidden);
        EXPECT_FALSE(hit()) << "without mask bit " << hidden;
        setSprite(0, 1, 50, 1, 0);
        draw(0, kEverythingOn & ~hidden);
        EXPECT_TRUE(hit()) << "without mask bit " << hidden;
    }
}
