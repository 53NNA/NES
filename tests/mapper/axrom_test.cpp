#include "src/mapper/axrom.h"

#include <gtest/gtest.h>

#include "tests/mapper/test_cartridge.h"

TEST(Axrom, SwitchesAllOfTheProgram) {
    Cartridge cartridge = makeCartridge(16, 1);
    Axrom mapper(cartridge);
    for (int bank = 0; bank < 8; bank++) {
        mapper.write(0x8000 + bank * 0x0FFF, bank);  // Any address will do.
        for (int offset = 0; offset < 32768; offset++) {
            ASSERT_EQ(mapper.read(0x8000 + offset), cartridge.prgRom[bank * 32768 + offset])
                << "bank " << bank << " offset " << offset;
        }
    }
}

TEST(Axrom, StartsWithTheFirstBankAndScreen) {
    Cartridge cartridge = makeCartridge(4, 1);
    Axrom mapper(cartridge);
    EXPECT_EQ(mapper.read(0x9000), cartridge.prgRom[0x1000]);
    EXPECT_EQ(mapper.mirroring(), Mirroring::FirstScreen);
}

TEST(Axrom, Bit4ChoosesTheScreen) {
    Cartridge cartridge = makeCartridge(4, 1);
    Axrom mapper(cartridge);
    mapper.write(0x8000, 0x11);
    EXPECT_EQ(mapper.mirroring(), Mirroring::SecondScreen);
    EXPECT_EQ(mapper.read(0x8000), cartridge.prgRom[32768]);
    mapper.write(0x8000, 0x01);
    EXPECT_EQ(mapper.mirroring(), Mirroring::FirstScreen);
}

TEST(Axrom, IgnoresTheOtherBitsAndWraps) {
    Cartridge cartridge = makeCartridge(4, 1);  // 2 banks of 32 KB
    Axrom mapper(cartridge);
    mapper.write(0x8000, 0xE8 | 3);
    EXPECT_EQ(mapper.mirroring(), Mirroring::FirstScreen);
    EXPECT_EQ(mapper.read(0x8000), cartridge.prgRom[32768]);
}
