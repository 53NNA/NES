#include "src/ppu/colors.h"

#include <gtest/gtest.h>

namespace {

int brightness(uint8_t color) {
    Rgb rgb = toRgb(color);
    return rgb.red + rgb.green + rgb.blue;
}

}  // namespace

TEST(Colors, WellKnownColors) {
    Rgb black = toRgb(0x0F);
    EXPECT_EQ(black.red + black.green + black.blue, 0);

    Rgb red = toRgb(0x16);
    EXPECT_GT(red.red, red.green + red.blue);
    Rgb green = toRgb(0x1A);
    EXPECT_GT(green.green, green.red + green.blue);
    Rgb blue = toRgb(0x12);
    EXPECT_GT(blue.blue, blue.red + blue.green);
}

TEST(Colors, EachRowIsBrighterThanTheOneBefore) {
    for (int hue = 0; hue < 13; hue++) {
        EXPECT_LT(brightness(hue), brightness(0x10 + hue)) << "hue " << hue;
        EXPECT_LT(brightness(0x10 + hue), brightness(0x20 + hue)) << "hue " << hue;
        EXPECT_LE(brightness(0x20 + hue), brightness(0x30 + hue)) << "hue " << hue;
    }
}

TEST(Colors, OnlySixBitsCount) { EXPECT_EQ(toRgb(0x56).red, toRgb(0x16).red); }
