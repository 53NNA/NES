#include "src/mapper/mmc1.h"

#include <gtest/gtest.h>

#include "tests/mapper/test_cartridge.h"

namespace {

constexpr uint16_t kControl = 0x8000;
constexpr uint16_t kChrBank0 = 0xA000;
constexpr uint16_t kChrBank1 = 0xC000;
constexpr uint16_t kPrgBank = 0xE000;

// Writes the 5 bits one at a time, as a program does.
void writeAll(Mapper& mapper, uint16_t address, int value) {
    for (int bit = 0; bit < 5; bit++) {
        mapper.write(address, (value >> bit) & 1);
    }
}

// Checks that 16 KB at `address` show this bank of the program.
void expectPrgBank(Mapper& mapper, const Cartridge& cartridge, uint16_t address, int bank) {
    for (int offset = 0; offset < 16384; offset += 7) {
        ASSERT_EQ(mapper.read(address + offset), cartridge.prgRom[bank * 16384 + offset])
            << "address " << address + offset << " bank " << bank;
    }
}

// The same for 4 KB of tiles.
void expectChrBank(Mapper& mapper, const Cartridge& cartridge, uint16_t address, int bank) {
    for (int offset = 0; offset < 4096; offset++) {
        ASSERT_EQ(mapper.readChr(address + offset), cartridge.chr[bank * 4096 + offset])
            << "address " << address + offset << " bank " << bank;
    }
}

}  // namespace

TEST(Mmc1, StartsWithTheFirstAndLastBanks) {
    Cartridge cartridge = makeCartridge(8, 1);
    Mmc1 mapper(cartridge);
    expectPrgBank(mapper, cartridge, 0x8000, 0);
    expectPrgBank(mapper, cartridge, 0xC000, 7);
}

TEST(Mmc1, FindsTheLastBankOfAnUnusualSize) {
    Cartridge cartridge = makeCartridge(5, 1);
    Mmc1 mapper(cartridge);
    expectPrgBank(mapper, cartridge, 0xC000, 4);
}

TEST(Mmc1, NothingHappensBeforeTheFifthWrite) {
    Cartridge cartridge = makeCartridge(8, 1);
    Mmc1 mapper(cartridge);
    for (int bit : {1, 1, 0, 0}) {
        mapper.write(kPrgBank, bit);
        expectPrgBank(mapper, cartridge, 0x8000, 0);
    }
    mapper.write(kPrgBank, 0);
    expectPrgBank(mapper, cartridge, 0x8000, 3);
}

TEST(Mmc1, OnlyTheLastAddressChoosesTheRegister) {
    Cartridge cartridge = makeCartridge(8, 1);
    Mmc1 mapper(cartridge);
    for (int i = 0; i < 4; i++) {
        mapper.write(kControl, i == 0);
    }
    mapper.write(0xFFFF, 0);
    expectPrgBank(mapper, cartridge, 0x8000, 1);
}

TEST(Mmc1, Bit7StartsOverAndFixesTheLastBank) {
    Cartridge cartridge = makeCartridge(8, 1);
    Mmc1 mapper(cartridge);
    writeAll(mapper, kControl, 0x02);  // 32 KB mode, vertical
    expectPrgBank(mapper, cartridge, 0xC000, 1);

    mapper.write(kPrgBank, 1);
    mapper.write(kPrgBank, 1);
    mapper.write(kControl, 0x80);
    expectPrgBank(mapper, cartridge, 0xC000, 7);
    EXPECT_EQ(mapper.mirroring(), Mirroring::Vertical);  // The rest is kept.

    writeAll(mapper, kPrgBank, 4);  // The two bits from before are forgotten.
    expectPrgBank(mapper, cartridge, 0x8000, 4);
}

TEST(Mmc1, ProgramModes) {
    Cartridge cartridge = makeCartridge(16, 1);
    Mmc1 mapper(cartridge);
    for (int bank = 0; bank < 16; bank++) {
        writeAll(mapper, kPrgBank, bank);
        for (int mode : {0, 1}) {
            writeAll(mapper, kControl, mode << 2);
            expectPrgBank(mapper, cartridge, 0x8000, bank / 2 * 2);
            expectPrgBank(mapper, cartridge, 0xC000, bank / 2 * 2 + 1);
        }
        writeAll(mapper, kControl, 2 << 2);
        expectPrgBank(mapper, cartridge, 0x8000, 0);
        expectPrgBank(mapper, cartridge, 0xC000, bank);
        writeAll(mapper, kControl, 3 << 2);
        expectPrgBank(mapper, cartridge, 0x8000, bank);
        expectPrgBank(mapper, cartridge, 0xC000, 15);
    }
}

TEST(Mmc1, LargeCartridgesHaveTwoHalves) {
    Cartridge cartridge = makeCartridge(32, 1);
    cartridge.chrIsRam = true;
    Mmc1 mapper(cartridge);
    writeAll(mapper, kPrgBank, 5);
    expectPrgBank(mapper, cartridge, 0x8000, 5);
    expectPrgBank(mapper, cartridge, 0xC000, 15);
    writeAll(mapper, kChrBank0, 0x10);
    expectPrgBank(mapper, cartridge, 0x8000, 16 + 5);
    expectPrgBank(mapper, cartridge, 0xC000, 16 + 15);
}

TEST(Mmc1, TilesInOneOrTwoHalves) {
    Cartridge cartridge = makeCartridge(2, 16);
    Mmc1 mapper(cartridge);
    for (int bank = 0; bank < 32; bank++) {
        int other = 31 - bank;
        writeAll(mapper, kChrBank0, bank);
        writeAll(mapper, kChrBank1, other);
        writeAll(mapper, kControl, 0x1C);
        expectChrBank(mapper, cartridge, 0x0000, bank);
        expectChrBank(mapper, cartridge, 0x1000, other);
        writeAll(mapper, kControl, 0x0C);  // All 8 KB together ignore bit 0.
        expectChrBank(mapper, cartridge, 0x0000, bank / 2 * 2);
        expectChrBank(mapper, cartridge, 0x1000, bank / 2 * 2 + 1);
    }
}

TEST(Mmc1, Mirroring) {
    Mmc1 mapper(makeCartridge(2, 1));
    const Mirroring kExpected[] = {Mirroring::FirstScreen, Mirroring::SecondScreen,
                                   Mirroring::Vertical, Mirroring::Horizontal};
    for (int value = 0; value < 4; value++) {
        writeAll(mapper, kControl, value);
        EXPECT_EQ(mapper.mirroring(), kExpected[value]) << value;
    }
}

TEST(Mmc1, ExtraRamHasBanks) {
    struct Case {
        size_t size;
        std::vector<int> registerValues;  // one for each bank
    };
    for (const Case& c : {Case{16384, {0x00, 0x08}}, Case{32768, {0x00, 0x04, 0x08, 0x0C}}}) {
        Cartridge cartridge = makeCartridge(2, 1);
        cartridge.prgRam.resize(c.size);
        Mmc1 mapper(cartridge);
        for (size_t bank = 0; bank < c.registerValues.size(); bank++) {
            writeAll(mapper, kChrBank0, c.registerValues[bank]);
            mapper.write(0x6000, 0x10 + bank);
            mapper.write(0x7FFF, 0x20 + bank);
        }
        for (size_t bank = 0; bank < c.registerValues.size(); bank++) {
            writeAll(mapper, kChrBank0, c.registerValues[bank]);
            EXPECT_EQ(mapper.read(0x6000), 0x10 + bank);
            EXPECT_EQ(mapper.read(0x7FFF), 0x20 + bank);
            EXPECT_EQ(mapper.prgRam()[bank * 8192], 0x10 + bank);
        }
    }
}

TEST(Mmc1, NormalRamIsNotAffectedByTheTileRegister) {
    Mmc1 mapper(makeCartridge(2, 4));
    mapper.write(0x6000, 0x42);
    writeAll(mapper, kChrBank0, 0x1F);
    EXPECT_EQ(mapper.read(0x6000), 0x42);
}
