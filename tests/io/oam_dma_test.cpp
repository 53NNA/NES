#include "src/io/oam_dma.h"

#include <gtest/gtest.h>

#include <array>

#include "src/memory/nes_bus.h"
#include "tests/ppu/mock_ppu.h"

TEST(OamDma, WaitsForARequest) {
    OamDma dma;
    EXPECT_FALSE(dma.pending());
    dma.request(0x02);
    EXPECT_TRUE(dma.pending());
}

TEST(OamDma, CopiesTheWholePageInOrder) {
    NesBus bus;
    MockPpu ppu;
    bus.connectPpu(&ppu);
    std::array<uint8_t, 256> sprites;
    for (int i = 0; i < 256; i++) {
        sprites[i] = 255 - i;
        bus.write(0x0300 + i, 255 - i);
    }
    // The bytes on either side must not be copied.
    bus.write(0x02FF, 0x77);
    bus.write(0x0400, 0x77);

    OamDma dma;
    dma.request(0x03);
    dma.run(bus, 0);

    EXPECT_EQ(ppu.spriteMemory(), sprites);
    EXPECT_FALSE(dma.pending());
}

TEST(OamDma, TakesOneMoreCycleWhenStartingOnAnOddCycle) {
    NesBus bus;
    OamDma dma;
    EXPECT_EQ(dma.run(bus, 100), 513);
    EXPECT_EQ(dma.run(bus, 101), 514);
}
