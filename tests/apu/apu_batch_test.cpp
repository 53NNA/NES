// Apu::run() must do exactly the same as calling tick() over and over.

#include <gtest/gtest.h>

#include <algorithm>
#include <random>

#include "src/apu/apu.h"

namespace {

void randomWrite(std::mt19937& random, Apu& one, Apu& other) {
    uint16_t address = 0x4000 + random() % 0x18;
    uint8_t value = random();
    if (address == 0x4015) {
        value |= random() % 2 == 0 ? 0x1F : 0;  // The channels are usually on.
    } else if (address == 0x4017) {
        value &= random() % 2 == 0 ? 0xFF : 0x3F;
    }
    one.write(address, value);
    other.write(address, value);
}

// What the console does when the DMC asks for a byte.
void serveDmc(std::mt19937& random, Apu& one, Apu& other) {
    ASSERT_EQ(one.dmc().needsByte(), other.dmc().needsByte());
    if (one.dmc().needsByte() && random() % 4 != 0) {
        uint8_t value = random();
        ASSERT_EQ(one.dmc().byteAddress(), other.dmc().byteAddress());
        one.dmc().giveByte(value);
        other.dmc().giveByte(value);
    }
}

class ApuBatchTest : public ::testing::TestWithParam<int> {
  protected:
    std::mt19937 random{static_cast<uint32_t>(GetParam())};
    Apu slow;
    Apu fast;
};

}  // namespace

TEST_P(ApuBatchTest, DoesTheSameAsSingleCycles) {
    for (int i = 0; i < 4000; i++) {
        int cycles = random() % 4 == 0 ? random() % 9000 : random() % 100;
        for (int j = 0; j < cycles; j++) {
            slow.tick();
        }
        fast.run(cycles);

        ASSERT_EQ(slow.frameIrqRequested(), fast.frameIrqRequested()) << "step " << i;
        ASSERT_EQ(slow.dmcIrqRequested(), fast.dmcIrqRequested()) << "step " << i;
        ASSERT_EQ(slow.takeSamples(), fast.takeSamples()) << "step " << i;
        serveDmc(random, slow, fast);
        if (random() % 4 == 0) {
            ASSERT_EQ(slow.read(0x4015), fast.read(0x4015)) << "step " << i;
        } else {
            randomWrite(random, slow, fast);
        }
    }
}

// No interrupt or request for a byte may come earlier than cyclesUntilEvent() says.
TEST_P(ApuBatchTest, KnowsForHowLongNothingHappens) {
    for (int i = 0; i < 4000; i++) {
        randomWrite(random, slow, fast);
        for (int j = random() % 300; j > 0; j--) {
            slow.tick();
        }
        serveDmc(random, slow, slow);

        bool irq = slow.frameIrqRequested();
        bool needsByte = slow.dmc().needsByte();
        int quiet = std::min(slow.cyclesUntilEvent() - 1, 40000);
        for (int j = 0; j < quiet; j++) {
            slow.tick();
            ASSERT_EQ(slow.frameIrqRequested(), irq) << "step " << i;
            ASSERT_EQ(slow.dmc().needsByte(), needsByte) << "step " << i;
        }
    }
}

INSTANTIATE_TEST_SUITE_P(Seeds, ApuBatchTest, ::testing::Range(1, 3));
