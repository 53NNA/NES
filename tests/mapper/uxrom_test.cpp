#include "src/mapper/uxrom.h"

#include <gtest/gtest.h>

#include "tests/mapper/test_cartridge.h"

TEST(Uxrom, StartsWithTheFirstAndLastBanks) {
    Cartridge cartridge = makeCartridge(8, 1);
    Uxrom mapper(cartridge);
    EXPECT_EQ(mapper.read(0x8000), cartridge.prgRom[0]);
    EXPECT_EQ(mapper.read(0xC000), cartridge.prgRom[7 * 16384]);
}

TEST(Uxrom, SwitchesTheLowerHalfAndKeepsTheUpperHalf) {
    Cartridge cartridge = makeCartridge(8, 1);
    Uxrom mapper(cartridge);
    for (int bank = 0; bank < 8; bank++) {
        mapper.write(kSafeWriteAddress, bank);
        for (int offset = 0; offset < 16384; offset++) {
            ASSERT_EQ(mapper.read(0x8000 + offset), cartridge.prgRom[bank * 16384 + offset])
                << "bank " << bank << " offset " << offset;
            ASSERT_EQ(mapper.read(0xC000 + offset), cartridge.prgRom[7 * 16384 + offset])
                << "bank " << bank << " offset " << offset;
        }
    }
}

TEST(Uxrom, BankNumbersPastTheEndWrap) {
    Cartridge cartridge = makeCartridge(4, 1);
    Uxrom mapper(cartridge);
    mapper.write(kSafeWriteAddress, 6);
    EXPECT_EQ(mapper.read(0x8000), cartridge.prgRom[2 * 16384]);
}

TEST(Uxrom, SwitchingDoesNotAffectChr) {
    Cartridge cartridge = makeCartridge(4, 1);
    cartridge.chrIsRam = true;
    Uxrom mapper(cartridge);
    mapper.writeChr(0x0123, 0x42);
    mapper.write(kSafeWriteAddress, 2);
    EXPECT_EQ(mapper.readChr(0x0123), 0x42);
}

TEST(Uxrom, HasBusConflicts) {
    Cartridge cartridge = makeCartridge(4, 4);
    Uxrom mapper(cartridge);
    mapper.write(0x8001, 3);  // The ROM holds 1 here, so the mapper sees 3 & 1.
    EXPECT_EQ(mapper.read(0x8000), cartridge.prgRom[16384]);
}
