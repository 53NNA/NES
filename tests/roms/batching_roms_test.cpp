// runFrame() lets the hardware catch up in batches. step() runs it in every cycle.
// Plays all the test programs in both ways, which must do exactly the same.

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

#include "benchmarks/state_hash.h"
#include "src/cartridge/ines_loader.h"
#include "src/console/console.h"
#include "tests/roms/test_rom_path.h"

namespace {

constexpr int kFrames = 60;

// How many groups the programs are in, so that they can run at the same time.
constexpr int kGroups = 8;

std::vector<std::string> allRoms() {
    // Any program tells us where the folder is.
    std::filesystem::path folder =
        std::filesystem::path(testRomPath("other/nestest.nes")).parent_path().parent_path();
    std::vector<std::string> roms;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(folder)) {
        if (entry.path().extension() == ".nes") {
            roms.push_back(entry.path().string());
        }
    }
    std::sort(roms.begin(), roms.end());
    return roms;
}

void pressRandomButton(std::mt19937& random, Console& one, Console& other) {
    Button button = static_cast<Button>(1 << random() % 8);
    bool pressed = random() % 2 == 0;
    one.controller1().setButton(button, pressed);
    other.controller1().setButton(button, pressed);
}

void playBothWays(const std::string& rom) {
    Cartridge cartridge = loadInesFile(rom);
    Console single(cartridge);
    Console batched(cartridge);
    std::mt19937 random(1);
    for (int frame = 0; frame < kFrames; frame++) {
        if (frame % 10 == 0) {
            pressRandomButton(random, single, batched);
        }
        uint64_t finished = single.ppu().finishedPictures();
        while (single.ppu().finishedPictures() == finished) {
            single.step();
        }
        batched.runFrame();

        StateHashes expected = hashState(single, single.takeSamples());
        StateHashes actual = hashState(batched, batched.takeSamples());
        ASSERT_EQ(actual.cpu, expected.cpu) << "frame " << frame;
        ASSERT_EQ(actual.picture, expected.picture) << "frame " << frame;
        ASSERT_EQ(actual.sound, expected.sound) << "frame " << frame;
        ASSERT_EQ(actual.memory, expected.memory) << "frame " << frame;
        ASSERT_EQ(actual.ppu, expected.ppu) << "frame " << frame;
    }
}

}  // namespace

class BatchingRoms : public ::testing::TestWithParam<int> {};

TEST_P(BatchingRoms, DoTheSameInBothWays) {
    std::vector<std::string> roms = allRoms();
    ASSERT_GT(roms.size(), 50u);
    for (size_t i = GetParam(); i < roms.size(); i += kGroups) {
        SCOPED_TRACE(roms[i]);
        playBothWays(roms[i]);
    }
}

INSTANTIATE_TEST_SUITE_P(Groups, BatchingRoms, ::testing::Range(0, kGroups));
