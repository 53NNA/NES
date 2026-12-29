#include "src/apu/envelope.h"

#include <gtest/gtest.h>

TEST(Envelope, ConstantVolume) {
    Envelope envelope;
    for (int volume = 0; volume < 16; volume++) {
        envelope.write(0x10 | volume);
        envelope.clock();
        EXPECT_EQ(envelope.volume(), volume);
    }
}

TEST(Envelope, FadesFrom15To0) {
    for (int period : {0, 1, 15}) {
        Envelope envelope;
        envelope.write(period);
        envelope.restart();
        envelope.clock();
        for (int volume = 15; volume > 0; volume--) {
            for (int i = 0; i <= period; i++) {
                ASSERT_EQ(envelope.volume(), volume) << "period " << period;
                envelope.clock();
            }
        }
        for (int i = 0; i < 50; i++) {
            ASSERT_EQ(envelope.volume(), 0);
            envelope.clock();
        }
    }
}

TEST(Envelope, LoopStartsAgainAt15) {
    Envelope envelope;
    envelope.write(0x20);
    envelope.restart();
    envelope.clock();
    for (int i = 0; i < 64; i++) {
        ASSERT_EQ(envelope.volume(), 15 - i % 16);
        envelope.clock();
    }
}

TEST(Envelope, RestartWaitsForTheNextClock) {
    Envelope envelope;
    envelope.restart();
    EXPECT_EQ(envelope.volume(), 0);
    envelope.clock();
    EXPECT_EQ(envelope.volume(), 15);
}
