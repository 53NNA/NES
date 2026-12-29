// Tests how the channels are combined. These ROMs play a wave on one channel, and
// the exact opposite of it on the DMC. If the mixer is right, almost nothing is
// left. They beep before and after, which shows how loud a normal sound is.

#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <vector>

#include "src/console/console.h"
#include "tests/roms/test_rom_path.h"

namespace {

// The loudness (root mean square) of the sound during the next frames.
double loudness(Console& console, int frames) {
    double sum = 0;
    size_t count = 0;
    for (int i = 0; i < frames; i++) {
        console.runFrame();
        for (float sample : console.takeSamples()) {
            sum += sample * sample;
            count++;
        }
    }
    return std::sqrt(sum / count);
}

// All of them beep about 3.5 seconds after the start, and the test comes next.
double loudnessOfFirstBeep(Console& console) {
    loudness(console, 200);
    double beep = loudness(console, 40);
    EXPECT_GT(beep, 0.03);
    loudness(console, 20);
    return beep;
}

void expectNearSilence(const std::string& name, int frames) {
    Console console(testRomPath(name), ::testing::TempDir());
    double beep = loudnessOfFirstBeep(console);
    EXPECT_LT(loudness(console, frames), beep * 0.05) << name;
}

}  // namespace

TEST(MixerRom, Square) { expectNearSilence("apu_mixer/square.nes", 600); }

TEST(MixerRom, Triangle) { expectNearSilence("apu_mixer/triangle.nes", 260); }

TEST(MixerRom, Dmc) { expectNearSilence("apu_mixer/dmc.nes", 360); }

// Noise cannot be cancelled. It should slowly fade in and out.
TEST(MixerRom, Noise) {
    Console console(testRomPath("apu_mixer/noise.nes"), ::testing::TempDir());
    loudnessOfFirstBeep(console);
    double start = loudness(console, 60);
    loudness(console, 260);
    double middle = loudness(console, 60);
    loudness(console, 370);
    double end = loudness(console, 60);
    EXPECT_GT(middle, start * 1.5);
    EXPECT_LT(end, middle * 0.3);
}
