// Tests the whole APU through its registers, as a program sees it.

#include "src/apu/apu.h"

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

class ApuTest : public ::testing::Test {
  protected:
    void run(int cycles) {
        for (int i = 0; i < cycles; i++) {
            apu.tick();
        }
    }

    // How often the sound goes from below to above 0 in half a second, times 2.
    double frequency() {
        run(kSecond / 4);  // Let it settle.
        apu.takeSamples();
        run(kSecond / 2);
        std::vector<float> samples = apu.takeSamples();
        int crossings = 0;
        for (size_t i = 1; i < samples.size(); i++) {
            crossings += samples[i - 1] < 0 && samples[i] >= 0;
        }
        return crossings * 2;
    }

    static constexpr int kSecond = 1789773;  // in CPU cycles

    Apu apu;
};

TEST_F(ApuTest, PulseChannelsPlayAnA) {
    // A = 440 Hz. A pulse wave has 8 steps of 2 * (period + 1) cycles.
    for (int channel : {0, 1}) {
        apu.write(0x4015, 1 << channel);
        apu.write(0x4000 + channel * 4, 0xBF);
        apu.write(0x4001 + channel * 4, 0x08);
        apu.write(0x4002 + channel * 4, 253);
        apu.write(0x4003 + channel * 4, 0);
        EXPECT_NEAR(frequency(), 440, 4) << "channel " << channel;
    }
}

TEST_F(ApuTest, TrianglePlaysOneOctaveLower) {
    // The same period gives half the frequency, because its wave has 32 steps.
    apu.write(0x4015, 0x04);
    apu.write(0x4008, 0xFF);
    apu.write(0x400A, 253);
    apu.write(0x400B, 0);
    EXPECT_NEAR(frequency(), 220, 4);
}

TEST_F(ApuTest, StatusShowsWhichChannelsPlay) {
    apu.write(0x4017, 0x40);  // no interrupts
    const uint16_t kStartRegisters[] = {0x4003, 0x4007, 0x400B, 0x400F};
    for (int channel = 0; channel < 4; channel++) {
        apu.write(0x4015, 0x0F);
        apu.write(kStartRegisters[channel], 0x08);
        run(1);
        EXPECT_EQ(apu.read(0x4015), 1 << channel);
        apu.write(0x4015, 0x0F & ~(1 << channel));
        EXPECT_EQ(apu.read(0x4015), 0);
    }
    apu.write(0x4015, 0x10);
    EXPECT_EQ(apu.read(0x4015), 0x10);
}

TEST_F(ApuTest, SoundStopsAfterItsLength) {
    apu.write(0x4015, 0x01);
    apu.write(0x4000, 0x1F);    // the length counter is not halted
    apu.write(0x4003, 5 << 3);  // length 4, so 2 frames
    run(29830 + 14000);
    EXPECT_EQ(apu.read(0x4015) & 0x01, 1);
    run(29830 / 2 + 2000);
    EXPECT_EQ(apu.read(0x4015) & 0x01, 0);
}

TEST_F(ApuTest, ReadingTheStatusClearsOnlyTheFrameInterrupt) {
    apu.write(0x4010, 0x8F);
    apu.write(0x4015, 0x10);
    run(10);
    apu.dmc().giveByte(0);
    run(29840);
    EXPECT_TRUE(apu.frameIrqRequested());
    EXPECT_TRUE(apu.dmcIrqRequested());
    EXPECT_EQ(apu.read(0x4015) & 0xC0, 0xC0);
    EXPECT_FALSE(apu.frameIrqRequested());
    EXPECT_TRUE(apu.dmcIrqRequested());

    apu.write(0x4015, 0x00);  // This is what clears the other one.
    EXPECT_FALSE(apu.dmcIrqRequested());
}

TEST_F(ApuTest, OtherRegistersCannotBeRead) {
    run(29840);
    for (int address = 0x4000; address < 0x4015; address++) {
        EXPECT_EQ(apu.read(address), 0);
    }
    EXPECT_TRUE(apu.frameIrqRequested());
}

TEST_F(ApuTest, ResetSilencesEverything) {
    apu.write(0x4015, 0x1F);
    for (uint16_t address : {0x4003, 0x4007, 0x400B, 0x400F}) {
        apu.write(address, 0x08);
    }
    run(29840);
    EXPECT_NE(apu.read(0x4015), 0);
    apu.reset();
    EXPECT_EQ(apu.read(0x4015), 0);
}
