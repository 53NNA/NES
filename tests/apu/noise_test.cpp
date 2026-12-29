#include "src/apu/noise.h"

#include <gtest/gtest.h>

#include <vector>

namespace {

Noise playing(uint8_t periodAndMode) {
    Noise noise;
    noise.length().setEnabled(true);
    noise.write(0, 0x3A);  // constant volume 10
    noise.write(2, periodAndMode);
    noise.write(3, 0);
    noise.length().applyWrites();
    return noise;
}

std::vector<bool> bits(Noise& noise, int count, int period) {
    std::vector<bool> result;
    for (int i = 0; i < count; i++) {
        result.push_back(noise.output() != 0);
        for (int cycle = 0; cycle < period; cycle++) {
            noise.tick();
        }
    }
    return result;
}

// After how many bits does it start again?
int repeatsAfter(const std::vector<bool>& bits, int longest) {
    for (int length = 1; length <= longest; length++) {
        bool same = true;
        for (size_t i = 0; same && i + length < bits.size(); i++) {
            same = bits[i] == bits[i + length];
        }
        if (same) {
            return length;
        }
    }
    return -1;
}

}  // namespace

TEST(Noise, LongModeRepeatsAfter32767Bits) {
    Noise noise = playing(0x00);
    EXPECT_EQ(repeatsAfter(bits(noise, 70000, 4), 32767), 32767);
}

TEST(Noise, ShortModeRepeatsAfter93Bits) {
    Noise noise = playing(0x80);
    int length = repeatsAfter(bits(noise, 1000, 4), 200);
    EXPECT_EQ(length, 93);
}

TEST(Noise, PeriodSetsTheSpeed) {
    Noise fast = playing(0x00);
    Noise slow = playing(0x0F);
    EXPECT_EQ(bits(fast, 100, 4), bits(slow, 100, 4068));
}

TEST(Noise, UsesTheEnvelopeAndTheLengthCounter) {
    Noise noise = playing(0x00);
    while (noise.output() == 0) {
        noise.tick();
    }
    EXPECT_EQ(noise.output(), 10);
    noise.length().setEnabled(false);
    EXPECT_EQ(noise.output(), 0);
}
