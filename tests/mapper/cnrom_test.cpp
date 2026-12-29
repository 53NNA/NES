#include "src/mapper/cnrom.h"

#include <gtest/gtest.h>

#include "tests/mapper/test_cartridge.h"

TEST(Cnrom, StartsWithTheFirstChrBank) {
    Cartridge cartridge = makeCartridge(2, 4);
    Cnrom mapper(cartridge);
    EXPECT_EQ(mapper.readChr(0x0000), cartridge.chr[0]);
}

TEST(Cnrom, SwitchesAllEightKilobytesOfChr) {
    Cartridge cartridge = makeCartridge(2, 4);
    Cnrom mapper(cartridge);
    for (int bank = 0; bank < 4; bank++) {
        mapper.write(kSafeWriteAddress, bank);
        for (int address = 0; address <= 0x1FFF; address++) {
            ASSERT_EQ(mapper.readChr(address), cartridge.chr[bank * 8192 + address])
                << "bank " << bank << " address " << address;
        }
    }
}

TEST(Cnrom, BankNumbersPastTheEndWrap) {
    Cartridge cartridge = makeCartridge(2, 4);
    Cnrom mapper(cartridge);
    mapper.write(kSafeWriteAddress, 6);
    EXPECT_EQ(mapper.readChr(0x0000), cartridge.chr[2 * 8192]);
}

TEST(Cnrom, PrgNeverMoves) {
    Cartridge cartridge = makeCartridge(2, 4);
    Cnrom mapper(cartridge);
    mapper.write(kSafeWriteAddress, 3);
    for (int address = 0x8000; address <= 0xFFFF; address++) {
        ASSERT_EQ(mapper.read(address), cartridge.prgRom[address - 0x8000])
            << "address " << address;
    }
}

TEST(Cnrom, SixteenKilobytesOfPrgAppearTwice) {
    Cartridge cartridge = makeCartridge(1, 4);
    Cnrom mapper(cartridge);
    EXPECT_EQ(mapper.read(0x8001), cartridge.prgRom[1]);
    EXPECT_EQ(mapper.read(0xC001), cartridge.prgRom[1]);
}

TEST(Cnrom, HasBusConflicts) {
    Cartridge cartridge = makeCartridge(4, 4);
    Cnrom mapper(cartridge);
    mapper.write(0x8001, 3);  // The ROM holds 1 here, so the mapper sees 3 & 1.
    EXPECT_EQ(mapper.readChr(0x0000), cartridge.chr[8192]);
}
