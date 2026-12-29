#include "src/apu/pulse.h"

#include <gtest/gtest.h>

#include <string>

namespace {

// Starts a note that goes on forever, with constant volume 9.
Pulse playing(int duty, int period) {
    Pulse pulse(true);
    pulse.length().setEnabled(true);
    pulse.write(0, duty << 6 | 0x39);
    pulse.write(1, 0x08);  // a sweep that never mutes
    pulse.write(2, period & 0xFF);
    pulse.write(3, period >> 8);
    pulse.length().applyWrites();
    return pulse;
}

// One character for each step of the wave.
std::string wave(Pulse& pulse, int period, int steps) {
    std::string result;
    for (int step = 0; step < steps; step++) {
        result += pulse.output() == 9 ? '#' : pulse.output() == 0 ? '.' : '?';
        for (int i = 0; i <= period; i++) {
            pulse.tick();
        }
    }
    return result;
}

}  // namespace

TEST(Pulse, FourWaveShapes) {
    std::string shapes[4] = {".#......", ".##.....", ".####...", "#..#####"};
    for (int duty = 0; duty < 4; duty++) {
        Pulse pulse = playing(duty, 20);
        EXPECT_EQ(wave(pulse, 20, 16), shapes[duty] + shapes[duty]) << "duty " << duty;
    }
}

TEST(Pulse, UsesAllElevenBitsOfThePeriod) {
    Pulse pulse = playing(2, 0x5A5);
    EXPECT_EQ(wave(pulse, 0x5A5, 8), ".####...");
}

TEST(Pulse, SilentWhenTheLengthRunsOut) {
    Pulse pulse(true);
    pulse.length().setEnabled(true);
    pulse.write(0, 0xDF);
    pulse.write(1, 0x08);
    pulse.write(2, 100);
    pulse.write(3, 3 << 3);  // length 2
    pulse.length().applyWrites();
    EXPECT_EQ(pulse.output(), 15);
    pulse.clockLengthAndSweep();
    pulse.length().applyWrites();
    EXPECT_EQ(pulse.output(), 15);
    pulse.clockLengthAndSweep();
    EXPECT_EQ(pulse.output(), 0);
}

TEST(Pulse, SilentWhenThePeriodIsTooShort) {
    Pulse pulse = playing(3, 8);
    EXPECT_EQ(pulse.output(), 9);
    pulse.write(2, 7);
    EXPECT_EQ(pulse.output(), 0);
}

TEST(Pulse, SweepChangesTheNote) {
    Pulse pulse = playing(2, 100);
    pulse.write(1, 0x81);  // 100 + 50
    pulse.clockLengthAndSweep();
    wave(pulse, 100, 1);  // The current step still has the old length.
    EXPECT_EQ(wave(pulse, 150, 7), "####...");
}

TEST(Pulse, NewNoteRestartsTheWaveAndTheEnvelope) {
    Pulse pulse = playing(3, 50);
    wave(pulse, 50, 1);
    EXPECT_EQ(pulse.output(), 0);
    pulse.write(0, 0xE0);  // from now on fade
    pulse.write(3, 0);
    pulse.clockEnvelope();
    EXPECT_EQ(pulse.output(), 15);
}
