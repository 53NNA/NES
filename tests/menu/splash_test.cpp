#include "src/menu/splash.h"

#include <gtest/gtest.h>

#include <string>

#include "tests/end_to_end/picture.h"

TEST(Splash, EndsByItselfAfterAFewSeconds) {
    Splash splash;
    int pictures = 0;
    while (!splash.finished() && pictures < 1000) {
        splash.advance();
        pictures++;
    }
    EXPECT_EQ(pictures, 270);  // 4.5 seconds
    splash.advance();
    EXPECT_TRUE(splash.finished());
}

TEST(Splash, CanBeSkipped) {
    Splash splash;
    EXPECT_FALSE(splash.finished());
    splash.skip();
    EXPECT_TRUE(splash.finished());
}

// We looked at each of these pictures before writing down its checksum.
TEST(Splash, Pictures) {
    struct Moment {
        std::string name;
        int time;
        uint32_t checksum;
    };
    const Moment kMoments[] = {
        {"splash_start", 0, 0x41ceceff},   {"splash_sliding", 25, 0xb0ef753f},
        {"splash_power", 70, 0x63703565},  {"splash_one_chip", 80, 0xc84763d5},
        {"splash_title", 125, 0x701d633d},
    };
    Splash splash;
    int time = 0;
    for (const Moment& moment : kMoments) {
        for (; time < moment.time; time++) {
            splash.advance();
        }
        Frame frame = splash.draw();
        uint32_t actual = pictureChecksum(frame);
        if (actual != moment.checksum) {
            ADD_FAILURE() << moment.name << " looks different. Its checksum is 0x" << std::hex
                          << actual << ". See " << savePicture(frame, moment.name);
        }
    }
}
