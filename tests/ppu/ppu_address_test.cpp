// Which addresses the cartridge sees while the PPU draws. Some mappers count
// lines by watching bit 12, which is called A12.

#include <gtest/gtest.h>

#include <vector>

#include "src/mapper/nrom.h"
#include "src/ppu/ppu.h"
#include "tests/mapper/test_cartridge.h"

namespace {

class WatchingMapper : public Nrom {
  public:
    using Nrom::Nrom;
    void ppuAddressChanged(uint16_t address) override { addresses.push_back(address); }

    std::vector<uint16_t> addresses;
};

}  // namespace

class PpuAddressTest : public ::testing::Test {
  protected:
    void runTo(int scanline, int dot) {
        do {
            ppu.tick();
        } while (!ppu.timing().isAt(scanline, dot));
    }

    // The dots of line 100 where A12 becomes 1 after it was 0 for over 9 dots.
    std::vector<int> risingDots(uint8_t control) {
        ppu.write(0x2001, 0x18);
        ppu.write(0x2000, control);
        runTo(99, 200);
        mapper.addresses.clear();
        std::vector<int> dots;
        int low = 0;
        bool a12 = true;
        while (!ppu.timing().isAt(101, 0)) {
            ppu.tick();
            low += a12 ? 0 : 1;
            for (uint16_t address : mapper.addresses) {
                bool next = (address & 0x1000) != 0;
                if (next && !a12 && low > 9 && ppu.timing().scanline() == 100) {
                    dots.push_back(ppu.timing().dot());
                }
                low = next ? 0 : low;
                a12 = next;
            }
            mapper.addresses.clear();
        }
        return dots;
    }

    WatchingMapper mapper{makeCartridge(1, 1)};
    Ppu ppu{mapper};
};

TEST_F(PpuAddressTest, RisesOncePerLineWithSpritesInTheSecondTable) {
    EXPECT_EQ(risingDots(0x08), std::vector<int>{261});
}

TEST_F(PpuAddressTest, RisesLaterWithTheBackgroundInTheSecondTable) {
    EXPECT_EQ(risingDots(0x10), std::vector<int>{325});
}

TEST_F(PpuAddressTest, NeverRisesWithBothInTheSameTable) {
    EXPECT_TRUE(risingDots(0x00).empty());
    EXPECT_TRUE(risingDots(0x18).empty());
}

TEST_F(PpuAddressTest, FreePlacesOfTallSpritesUseTheSecondTable) {
    // There are no sprites on this line, so all of them are tile $FF, which is odd.
    for (int i = 0; i < 256; i++) {
        ppu.write(0x2004, 0xF0);
    }
    EXPECT_EQ(risingDots(0x20), std::vector<int>{261});
}

TEST_F(PpuAddressTest, ShowsTheAddressThatTheProgramSets) {
    ppu.write(0x2006, 0x10);
    EXPECT_EQ(mapper.addresses, std::vector<uint16_t>{0});  // Not before the second write.
    mapper.addresses.clear();
    ppu.write(0x2006, 0x34);
    ppu.write(0x2007, 0);
    ppu.read(0x2007);
    EXPECT_EQ(mapper.addresses, (std::vector<uint16_t>{0x1034, 0x1035, 0x1036}));
}

TEST_F(PpuAddressTest, HidesTheProgramsAddressWhileDrawing) {
    ppu.write(0x2001, 0x18);
    runTo(100, 100);
    mapper.addresses.clear();
    ppu.write(0x2006, 0x10);
    ppu.write(0x2006, 0x34);
    EXPECT_TRUE(mapper.addresses.empty());
}

TEST_F(PpuAddressTest, LookingAtMemoryHasNoSideEffects) {
    ppu.memory().read(0x1000);
    EXPECT_TRUE(mapper.addresses.empty());
}
