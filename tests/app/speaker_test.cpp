#include "src/app/speaker.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "src/apu/sampler.h"

// SDL's "disk" driver writes the sound to a file instead of playing it.
TEST(Speaker, PlaysExactlyTheSamplesItWasGiven) {
    std::string path = ::testing::TempDir() + "/sound.raw";
    setenv("SDL_AUDIODRIVER", "disk", 1);
    setenv("SDL_DISKAUDIOFILE", path.c_str(), 1);

    std::vector<float> samples;
    for (int i = 0; i < 3000; i++) {
        samples.push_back((i % 100 + 1) / 200.0f);  // never 0, so it stands out
    }
    {
        Speaker speaker;
        speaker.play(samples);
        for (int i = 0; i < 500 && speaker.queuedSamples() > 0; i++) {
            SDL_Delay(10);
        }
        EXPECT_EQ(speaker.queuedSamples(), 0);
        SDL_Delay(100);  // for the last part, which is no longer in the queue
    }

    std::vector<float> played;
    std::ifstream file(path, std::ios::binary);
    float value = 0;
    while (file.read(reinterpret_cast<char*>(&value), sizeof(value))) {
        played.push_back(value);
    }
    auto start = std::find_if(played.begin(), played.end(), [](float v) { return v != 0; });
    ASSERT_GE(played.end() - start, 3000);
    EXPECT_TRUE(std::equal(samples.begin(), samples.end(), start));
}

TEST(Speaker, DoesNotFallFarBehind) {
    setenv("SDL_AUDIODRIVER", "dummy", 1);
    Speaker speaker;
    for (int i = 0; i < 100; i++) {
        speaker.play(std::vector<float>(800));
    }
    EXPECT_GT(speaker.queuedSamples(), 0);
    EXPECT_LT(speaker.queuedSamples(), kSampleRate / 5);
}

TEST(Speaker, WorksWithoutASoundDevice) {
    setenv("SDL_AUDIODRIVER", "there_is_no_such_driver", 1);
    Speaker speaker;
    speaker.play(std::vector<float>(800));
    EXPECT_EQ(speaker.queuedSamples(), 0);
}
