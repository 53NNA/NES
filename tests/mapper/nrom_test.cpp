#include "src/mapper/nrom.h"

#include <gtest/gtest.h>

#include "tests/mapper/test_cartridge.h"

TEST(Nrom, ThirtyTwoKilobytesFillTheWholeSpace) {
    Cartridge cartridge = makeCartridge(2, 1);
    Nrom mapper(cartridge);
    for (int address = 0x8000; address <= 0xFFFF; address++) {
        ASSERT_EQ(mapper.read(address), cartridge.prgRom[address - 0x8000])
            << "address " << address;
    }
}

TEST(Nrom, SixteenKilobytesAppearTwice) {
    Cartridge cartridge = makeCartridge(1, 1);
    Nrom mapper(cartridge);
    for (int offset = 0; offset < 16384; offset++) {
        ASSERT_EQ(mapper.read(0x8000 + offset), cartridge.prgRom[offset]) << "offset " << offset;
        ASSERT_EQ(mapper.read(0xC000 + offset), cartridge.prgRom[offset]) << "offset " << offset;
    }
}

TEST(Nrom, ChrIsFixed) {
    Cartridge cartridge = makeCartridge(1, 1);
    Nrom mapper(cartridge);
    for (int address = 0; address <= 0x1FFF; address++) {
        ASSERT_EQ(mapper.readChr(address), cartridge.chr[address]) << "address " << address;
    }
}

TEST(Nrom, WritesToRomDoNothing) {
    Cartridge cartridge = makeCartridge(2, 2);
    Nrom mapper(cartridge);
    mapper.write(kSafeWriteAddress, 1);
    EXPECT_EQ(mapper.read(0x8000), cartridge.prgRom[0]);
    EXPECT_EQ(mapper.read(0xFFFF), cartridge.prgRom[0x7FFF]);
    EXPECT_EQ(mapper.readChr(0x0000), cartridge.chr[0]);
}
