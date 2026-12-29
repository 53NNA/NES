// Tests the PPU through its registers at $2000-$2007, as a program sees it.

#include <gtest/gtest.h>

#include "src/mapper/nrom.h"
#include "src/ppu/ppu.h"
#include "tests/mapper/test_cartridge.h"

class PpuRegistersTest : public ::testing::Test {
  protected:
    static Cartridge makeRamCartridge() {
        Cartridge cartridge = makeCartridge(1, 1);
        cartridge.chrIsRam = true;
        cartridge.mirroring = Mirroring::Vertical;
        return cartridge;
    }

    void setAddress(uint16_t address) {
        ppu.write(0x2006, address >> 8);
        ppu.write(0x2006, address & 0xFF);
    }

    Nrom mapper{makeRamCartridge()};
    Ppu ppu{mapper};
};

TEST_F(PpuRegistersTest, DataWritesGoToMemoryAndMoveOn) {
    setAddress(0x2108);
    ppu.write(0x2007, 0x11);
    ppu.write(0x2007, 0x22);
    EXPECT_EQ(ppu.memory().read(0x2108), 0x11);
    EXPECT_EQ(ppu.memory().read(0x2109), 0x22);
}

TEST_F(PpuRegistersTest, ControlBit2MovesDownARow) {
    ppu.write(0x2000, 0x04);
    setAddress(0x2108);
    ppu.write(0x2007, 0x11);
    ppu.write(0x2007, 0x22);
    EXPECT_EQ(ppu.memory().read(0x2108), 0x11);
    EXPECT_EQ(ppu.memory().read(0x2128), 0x22);
}

TEST_F(PpuRegistersTest, DataReadsAreOneBehind) {
    setAddress(0x2000);
    ppu.write(0x2007, 0x11);
    ppu.write(0x2007, 0x22);
    setAddress(0x2000);
    ppu.read(0x2007);  // whatever was fetched before
    EXPECT_EQ(ppu.read(0x2007), 0x11);
    EXPECT_EQ(ppu.read(0x2007), 0x22);
}

TEST_F(PpuRegistersTest, PaletteReadsAreImmediate) {
    setAddress(0x3F01);
    ppu.write(0x2007, 0x2A);
    setAddress(0x2F01);
    ppu.write(0x2007, 0x77);

    ppu.write(0x2000, 0x00);  // Leaves 0 on the bus.
    setAddress(0x3F01);
    EXPECT_EQ(ppu.read(0x2007) & 0x3F, 0x2A);
    // Meanwhile the buffer got the nametable byte underneath.
    setAddress(0x2000);
    EXPECT_EQ(ppu.read(0x2007), 0x77);
}

TEST_F(PpuRegistersTest, GrayscaleAffectsPaletteReads) {
    setAddress(0x3F01);
    ppu.write(0x2007, 0x2A);
    ppu.write(0x2001, 0x01);
    setAddress(0x3F01);
    EXPECT_EQ(ppu.read(0x2007) & 0x3F, 0x20);
}

TEST_F(PpuRegistersTest, ReadingStatusResetsTheWriteOrder) {
    ppu.write(0x2006, 0x3F);
    ppu.read(0x2002);
    setAddress(0x2108);
    ppu.write(0x2007, 0x11);
    EXPECT_EQ(ppu.memory().read(0x2108), 0x11);
}

TEST_F(PpuRegistersTest, ScrollAndAddressShareTheWriteOrder) {
    ppu.write(0x2005, 0x00);  // first write
    ppu.write(0x2006, 0x05);  // so this is the second: the low byte
    ppu.write(0x2007, 0x11);
    EXPECT_EQ(ppu.memory().read(0x0005), 0x11);
}

TEST_F(PpuRegistersTest, SpriteMemory) {
    ppu.write(0x2003, 0x10);
    ppu.write(0x2004, 0x11);
    ppu.write(0x2004, 0x22);
    EXPECT_EQ(ppu.spriteMemory().at(0x10), 0x11);
    EXPECT_EQ(ppu.spriteMemory().at(0x11), 0x22);
    ppu.write(0x2003, 0x10);
    EXPECT_EQ(ppu.read(0x2004), 0x11);
}

TEST_F(PpuRegistersTest, WriteOnlyRegistersReturnWhatIsLeftOnTheBus) {
    ppu.write(0x2003, 0x5A);
    for (uint16_t address : {0x2000, 0x2001, 0x2003, 0x2005, 0x2006}) {
        EXPECT_EQ(ppu.read(address), 0x5A) << "address " << address;
    }
}

TEST_F(PpuRegistersTest, StatusOnlyDrivesItsThreeFlags) {
    ppu.write(0x2000, 0xFF);
    EXPECT_EQ(ppu.read(0x2002), 0x1F);
}

TEST_F(PpuRegistersTest, ColorsLeaveTheTopTwoBitsAlone) {
    setAddress(0x3F01);
    ppu.write(0x2007, 0x2A);
    setAddress(0x3F01);
    ppu.write(0x2003, 0xC0);
    EXPECT_EQ(ppu.read(0x2007), 0xC0 | 0x2A);
}
