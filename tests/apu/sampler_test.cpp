#include "src/apu/sampler.h"

#include <gtest/gtest.h>

#include <cmath>

namespace {

constexpr int kSecond = 1789773;  // in CPU cycles

// The largest sample of a wave with this frequency, once it has settled.
float loudness(double frequency) {
    Sampler sampler;
    for (int i = 0; i < kSecond / 2; i++) {
        double angle = 2 * 3.14159265 * frequency * i / kSecond;
        sampler.add(static_cast<float>(0.5 + 0.5 * std::sin(angle)));
    }
    std::vector<float> samples = sampler.take();
    float largest = 0;
    for (size_t i = samples.size() / 2; i < samples.size(); i++) {
        largest = std::max(largest, std::abs(samples[i]));
    }
    return largest;
}

}  // namespace

TEST(Sampler, MakesTheRightNumberOfSamples) {
    Sampler sampler;
    for (int i = 0; i < kSecond / 2; i++) {
        sampler.add(0);
    }
    EXPECT_NEAR(static_cast<double>(sampler.take().size()), kSampleRate / 2, 1);
    EXPECT_TRUE(sampler.take().empty());
}

TEST(Sampler, ThrowsAwaySoundThatNobodyTakes) {
    Sampler sampler;
    for (int i = 0; i < 3 * kSecond; i++) {
        sampler.add(0);
    }
    EXPECT_EQ(sampler.take().size(), static_cast<size_t>(kSampleRate));
}

TEST(Sampler, KeepsNotesAndRemovesTheRest) {
    EXPECT_NEAR(loudness(1000), 0.5f, 0.03f);  // normal notes pass
    EXPECT_LT(loudness(5), 0.05f);             // too low to hear
    EXPECT_LT(loudness(200000), 0.08f);        // too high to hear
}

TEST(Sampler, ConstantLevelBecomesSilence) {
    Sampler sampler;
    for (int i = 0; i < kSecond / 4; i++) {
        sampler.add(0.8f);
    }
    EXPECT_NEAR(sampler.take().back(), 0.0f, 0.001f);
}
