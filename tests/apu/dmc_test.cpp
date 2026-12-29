#include "src/apu/dmc.h"

#include <gtest/gtest.h>

#include <vector>

namespace {

constexpr int kFastest = 54;

// Runs it and answers its requests with `value`. Returns the addresses it read.
std::vector<uint16_t> run(Dmc& dmc, int cycles, uint8_t value) {
    std::vector<uint16_t> addresses;
    for (int i = 0; i < cycles; i++) {
        dmc.tick();
        if (dmc.needsByte()) {
            addresses.push_back(dmc.byteAddress());
            dmc.giveByte(value);
        }
    }
    return addresses;
}

}  // namespace

TEST(Dmc, ReadsTheWholeRecording) {
    Dmc dmc;
    dmc.write(0, 0x0F);
    dmc.write(2, 0x12);  // $C000 + $12 * 64
    dmc.write(3, 0x02);  // 2 * 16 + 1 bytes
    dmc.setEnabled(true, false);
    EXPECT_TRUE(dmc.active());

    std::vector<uint16_t> addresses = run(dmc, 40 * 8 * kFastest, 0);
    ASSERT_EQ(addresses.size(), 33u);
    for (int i = 0; i < 33; i++) {
        EXPECT_EQ(addresses[i], 0xC480 + i);
    }
    EXPECT_FALSE(dmc.active());
}

TEST(Dmc, WaitsAMomentBeforeTheFirstByte) {
    for (bool odd : {false, true}) {
        Dmc dmc;
        dmc.setEnabled(true, odd);
        int cycles = 0;
        while (!dmc.needsByte() && cycles < 100) {
            dmc.tick();
            cycles++;
        }
        EXPECT_EQ(cycles, odd ? 2 : 3);
    }
}

TEST(Dmc, WrapsFromTheEndOfMemoryTo8000) {
    Dmc dmc;
    dmc.write(0, 0x0F);
    dmc.write(2, 0xFF);  // $FFC0
    dmc.write(3, 0x04);  // 65 bytes
    dmc.setEnabled(true, false);
    std::vector<uint16_t> addresses = run(dmc, 70 * 8 * kFastest, 0);
    ASSERT_EQ(addresses.size(), 65u);
    EXPECT_EQ(addresses[63], 0xFFFF);
    EXPECT_EQ(addresses[64], 0x8000);
}

TEST(Dmc, BitsMoveTheLevelUpAndDown) {
    Dmc dmc;
    dmc.write(0, 0x0F);
    dmc.write(1, 64);
    dmc.write(3, 0);  // 1 byte
    dmc.setEnabled(true, false);
    std::vector<int> levels;
    int last = dmc.output();
    for (int i = 0; i < 20 * kFastest; i++) {
        run(dmc, 1, 0b00000111);  // The lowest bit comes first.
        if (dmc.output() != last) {
            last = dmc.output();
            levels.push_back(last);
        }
    }
    EXPECT_EQ(levels, (std::vector<int>{66, 68, 70, 68, 66, 64, 62, 60}));
}

TEST(Dmc, LevelStaysBetween0And127) {
    Dmc dmc;
    dmc.write(0, 0x4F);
    dmc.write(1, 0xFF);  // The highest bit does not exist.
    EXPECT_EQ(dmc.output(), 127);
    dmc.setEnabled(true, false);
    run(dmc, 5000, 0xFF);
    EXPECT_EQ(dmc.output(), 127);
    run(dmc, 100 * kFastest, 0x00);
    EXPECT_EQ(dmc.output(), 1);  // It moves by 2, and stops before going below 0.
}

TEST(Dmc, PeriodsOfAllRates) {
    int periods[16] = {428, 380, 340, 320, 286, 254, 226, 214, 190, 160, 142, 128, 106, 84, 72, 54};
    for (int rate = 0; rate < 16; rate++) {
        Dmc dmc;
        dmc.write(0, 0x40 | rate);
        dmc.setEnabled(true, false);
        run(dmc, 10000, 0);
        // It needs a new byte every 8 bits.
        EXPECT_EQ(run(dmc, periods[rate] * 8 * 10, 0).size(), 10u) << "rate " << rate;
    }
}

TEST(Dmc, LoopStartsAgainWithoutAnInterrupt) {
    Dmc dmc;
    dmc.write(0, 0xCF);
    dmc.write(3, 0);
    dmc.setEnabled(true, false);
    std::vector<uint16_t> addresses = run(dmc, 5000, 0);
    EXPECT_GT(addresses.size(), 5u);
    EXPECT_EQ(addresses.back(), 0xC000);
    EXPECT_TRUE(dmc.active());
    EXPECT_FALSE(dmc.irqRequested());
}

TEST(Dmc, InterruptsAtTheEnd) {
    Dmc dmc;
    dmc.write(0, 0x8F);
    dmc.write(3, 0);
    dmc.setEnabled(true, false);
    EXPECT_FALSE(dmc.irqRequested());
    run(dmc, 10, 0);
    EXPECT_TRUE(dmc.irqRequested());
    dmc.write(0, 0x0F);  // Not allowing it any more also clears it.
    EXPECT_FALSE(dmc.irqRequested());
}

TEST(Dmc, SwitchingOffStopsReading) {
    Dmc dmc;
    dmc.write(0, 0x0F);
    dmc.write(3, 0x10);
    dmc.setEnabled(true, false);
    run(dmc, 1000, 0);
    dmc.setEnabled(false, false);
    EXPECT_FALSE(dmc.active());
    EXPECT_TRUE(run(dmc, 5000, 0).empty());
}

TEST(Dmc, SwitchingOnAgainDoesNotRestartIt) {
    Dmc dmc;
    dmc.write(0, 0x0F);
    dmc.write(3, 0x10);
    dmc.setEnabled(true, false);
    run(dmc, 1000, 0);
    uint16_t address = dmc.byteAddress();
    EXPECT_GT(address, 0xC000);
    dmc.setEnabled(true, false);
    EXPECT_EQ(dmc.byteAddress(), address);
}
