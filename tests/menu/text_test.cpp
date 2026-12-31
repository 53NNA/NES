#include "src/menu/text.h"

#include <gtest/gtest.h>

#include <map>

namespace {

constexpr uint8_t kColor = 0x30;

// The pixels in a part of the picture, one line of text for each row.
std::string look(const Frame& frame, int left, int top, int width, int height) {
    std::string result;
    for (int y = top; y < top + height; y++) {
        for (int x = left; x < left + width; x++) {
            result += frame.at(x, y) == kColor ? '#' : '.';
        }
        result += '\n';
    }
    return result;
}

std::string draw(const std::string& text) {
    Frame frame;
    drawText(frame, 0, 0, text, kColor);
    return look(frame, 0, 0, 32, 8);
}

}  // namespace

TEST(Text, DrawsLettersNextToEachOther) {
    Frame frame;
    drawText(frame, 10, 20, "F1", kColor);
    EXPECT_EQ(look(frame, 9, 19, 16, 9),
              "................\n"
              ".#####.....#....\n"
              ".#........##....\n"
              ".#.........#....\n"
              ".####......#....\n"
              ".#.........#....\n"
              ".#.........#....\n"
              ".#........###...\n"
              "................\n");
}

TEST(Text, CanBeLarger) {
    Frame small;
    Frame large;
    drawText(small, 0, 0, "R2", kColor);
    drawText(large, 0, 0, "R2", kColor, 3);
    for (int y = 0; y < 3 * kLetterSize; y++) {
        for (int x = 0; x < 3 * 2 * kLetterSize; x++) {
            ASSERT_EQ(large.at(x, y), small.at(x / 3, y / 3)) << x << ", " << y;
        }
    }
}

TEST(Text, EveryCharacterLooksDifferent) {
    std::map<std::string, char> seen;
    for (char c : std::string("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,:!?-_+&'\"()[]/#>")) {
        auto [other, isNew] = seen.insert({draw(std::string(1, c)), c});
        EXPECT_TRUE(isNew) << c << " looks like " << other->second;
    }
}

TEST(Text, SmallLettersAreDrawnAsCapitals) { EXPECT_EQ(draw("azm"), draw("AZM")); }

TEST(Text, UnknownCharactersBecomeOneQuestionMark) {
    EXPECT_EQ(draw("~A"), draw("?A"));
    EXPECT_EQ(draw("\u00e9A"), draw("?A"));  // 2 bytes
    EXPECT_EQ(draw("\u30bcA"), draw("?A"));  // 3 bytes
}

TEST(Text, KeepsWhatIsBehindTheLetters) {
    Frame frame;
    frame.set(0, 0, 0x21);
    drawText(frame, 0, 0, "A", kColor);  // This corner of an A is empty.
    EXPECT_EQ(frame.at(0, 0), 0x21);
}

TEST(Text, LeavesOutWhatDoesNotFit) {
    Frame frame;
    drawText(frame, kFrameWidth - 2, kFrameHeight - 2, "HH", kColor);
    drawText(frame, -3, -3, "H", kColor);
    int pixels = 0;
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            pixels += frame.at(x, y) == kColor ? 1 : 0;
        }
    }
    // The left side of the first H (2 pixels), and the bottom right part of the
    // other one: a whole row of 2 and 3 more on its right side.
    EXPECT_EQ(pixels, 2 + 5);
}
