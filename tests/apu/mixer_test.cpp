#include "src/apu/mixer.h"

#include <gtest/gtest.h>

TEST(Mixer, SilenceIsZeroAndEverythingIsAlmostOne) {
    EXPECT_EQ(mix(0, 0, 0, 0, 0), 0.0f);
    EXPECT_NEAR(mix(15, 15, 15, 15, 127), 1.0f, 0.01f);
}

// Worked out by hand from the formulas on the NESdev wiki.
TEST(Mixer, EachChannelAtFullVolume) {
    EXPECT_NEAR(mix(15, 0, 0, 0, 0), 0.1494f, 0.0001f);
    EXPECT_NEAR(mix(0, 15, 0, 0, 0), 0.1494f, 0.0001f);
    EXPECT_NEAR(mix(0, 0, 15, 0, 0), 0.2464f, 0.0001f);
    EXPECT_NEAR(mix(0, 0, 0, 15, 0), 0.1744f, 0.0001f);
    EXPECT_NEAR(mix(0, 0, 0, 0, 127), 0.5743f, 0.0001f);
}

TEST(Mixer, LoudSoundsMakeOthersQuieter) {
    float alone = mix(0, 0, 0, 15, 0);
    float withDmc = mix(0, 0, 0, 15, 127) - mix(0, 0, 0, 0, 127);
    EXPECT_LT(withDmc, alone * 0.6f);

    // The pulse channels have their own circuit, so they do not matter.
    EXPECT_NEAR(mix(15, 15, 0, 15, 0) - mix(15, 15, 0, 0, 0), alone, 0.0001f);
}
