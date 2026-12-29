#include "src/ppu/open_bus.h"

#include <gtest/gtest.h>

TEST(OpenBus, OnlyTheDrivenBitsChange) {
    OpenBus bus;
    bus.drive(0xFF, 0xFF);
    bus.drive(0x00, 0xE0);
    EXPECT_EQ(bus.value(), 0x1F);
    bus.drive(0xFF, 0x80);
    EXPECT_EQ(bus.value(), 0x9F);
}

TEST(OpenBus, FadesAfterAWhile) {
    OpenBus bus;
    bus.drive(0xFF, 0xFF);
    for (int frame = 0; frame < 20; frame++) {
        bus.endFrame();
    }
    EXPECT_EQ(bus.value(), 0xFF);
    for (int frame = 0; frame < 40; frame++) {
        bus.endFrame();
    }
    EXPECT_EQ(bus.value(), 0x00);
}

TEST(OpenBus, EachBitFadesOnItsOwn) {
    OpenBus bus;
    bus.drive(0xFF, 0xFF);
    for (int frame = 0; frame < 20; frame++) {
        bus.endFrame();
    }
    bus.drive(0xFF, 0x0F);  // Refresh only the lower half.
    for (int frame = 0; frame < 20; frame++) {
        bus.endFrame();
    }
    EXPECT_EQ(bus.value(), 0x0F);
}
