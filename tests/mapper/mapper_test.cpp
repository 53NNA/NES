// Tests what all mappers have in common.

#include "src/mapper/mapper.h"

#include <gtest/gtest.h>

#include "tests/cartridge/expect_error.h"
#include "tests/mapper/test_cartridge.h"

namespace {

// The smallest possible mapper. It lets each test choose the offsets, and
// remembers what was written to it, on a board with bus conflicts.
class TestMapper : public Mapper {
  public:
    using Mapper::Mapper;

    size_t prgBase = 0;
    size_t chrBase = 0;
    int selectCalls = 0;
    uint8_t selected = 0;

  protected:
    size_t prgOffset(uint16_t address) const override { return prgBase + (address - 0x8000); }
    size_t chrOffset(uint16_t address) const override { return chrBase + address; }
    void writeRegister(uint16_t address, uint8_t value) override {
        selectCalls++;
        selected = withBusConflict(address, value);
    }
};

}  // namespace

TEST(Mapper, RejectsSizesThatAreNotWholeBanks) {
    expectError([] { TestMapper mapper(makeCartridge(0, 1)); }, "PRG ROM");
    expectError([] { TestMapper mapper(makeCartridge(1, 0)); }, "CHR");

    Cartridge cartridge = makeCartridge(1, 1);
    cartridge.prgRom.pop_back();
    expectError([&] { TestMapper mapper(cartridge); }, "PRG ROM");

    cartridge = makeCartridge(1, 1);
    cartridge.chr.pop_back();
    expectError([&] { TestMapper mapper(cartridge); }, "CHR");

    cartridge = makeCartridge(1, 1);
    cartridge.prgRam.clear();
    expectError([&] { TestMapper mapper(cartridge); }, "PRG RAM");
}

TEST(Mapper, NothingAnswersBelowPrgRam) {
    TestMapper mapper(makeCartridge(2, 1));
    for (int address = 0x4020; address <= 0x5FFF; address++) {
        mapper.write(address, 0x55);
        ASSERT_EQ(mapper.read(address), 0) << "address " << address;
    }
    EXPECT_EQ(mapper.read(0x6000), 0);
    EXPECT_EQ(mapper.selectCalls, 0);
}

TEST(Mapper, PrgRamKeepsEveryByte) {
    TestMapper mapper(makeCartridge(2, 1));
    for (int address = 0x6000; address <= 0x7FFF; address++) {
        mapper.write(address, address % 251);
    }
    for (int address = 0x6000; address <= 0x7FFF; address++) {
        ASSERT_EQ(mapper.read(address), address % 251) << "address " << address;
    }
    EXPECT_EQ(mapper.selectCalls, 0);
}

TEST(Mapper, PrgRamStartsWithTheCartridgesContents) {
    Cartridge cartridge = makeCartridge(1, 1);
    cartridge.prgRam[0x1000] = 0x42;  // such as a trainer or a saved game
    TestMapper mapper(cartridge);
    EXPECT_EQ(mapper.read(0x7000), 0x42);
}

TEST(Mapper, PrgRamCanBeTakenOutForSaving) {
    TestMapper mapper(makeCartridge(1, 1));
    mapper.write(0x6000, 0x11);
    mapper.write(0x7FFF, 0x22);
    ASSERT_EQ(mapper.prgRam().size(), 8192u);
    EXPECT_EQ(mapper.prgRam().front(), 0x11);
    EXPECT_EQ(mapper.prgRam().back(), 0x22);
}

TEST(Mapper, OffsetsPastTheEndWrapAround) {
    Cartridge cartridge = makeCartridge(2, 2);
    TestMapper mapper(cartridge);
    mapper.prgBase = 5 * 16384;  // bank 5 of 2 is bank 1
    mapper.chrBase = 5 * 8192;
    EXPECT_EQ(mapper.read(0x8000), cartridge.prgRom[16384]);
    EXPECT_EQ(mapper.readChr(0x0000), cartridge.chr[8192]);
}

TEST(Mapper, WritingToRomSelectsABankAndKeepsTheRom) {
    Cartridge cartridge = makeCartridge(2, 1);
    cartridge.prgRom[0] = 0xFF;
    TestMapper mapper(cartridge);

    mapper.write(0x8000, 0x12);  // the first ROM address
    EXPECT_EQ(mapper.selected, 0x12);
    mapper.write(0xFFFF, 0x34);  // and the last
    EXPECT_EQ(mapper.selected, 0x34);

    EXPECT_EQ(mapper.selectCalls, 2);
    EXPECT_EQ(mapper.read(0x8000), 0xFF);
    EXPECT_EQ(mapper.read(0xFFFF), 0xFF);
}

TEST(Mapper, BusConflictAndsTheValueWithTheRom) {
    Cartridge cartridge = makeCartridge(2, 1);
    cartridge.prgRom[0x0123] = 0b00000110;
    TestMapper mapper(cartridge);
    mapper.write(0x8123, 0b00000011);
    EXPECT_EQ(mapper.selected, 0b00000010);
}

TEST(Mapper, ChrRomCannotBeWritten) {
    Cartridge cartridge = makeCartridge(1, 1);
    TestMapper mapper(cartridge);
    mapper.writeChr(0x0010, 0xEE);
    EXPECT_EQ(mapper.readChr(0x0010), cartridge.chr[0x0010]);
}

TEST(Mapper, ChrRamCanBeWritten) {
    Cartridge cartridge = makeCartridge(1, 2);
    cartridge.chrIsRam = true;
    TestMapper mapper(cartridge);
    mapper.writeChr(0x0010, 0xEE);
    EXPECT_EQ(mapper.readChr(0x0010), 0xEE);
    EXPECT_EQ(mapper.readChr(0x0011), cartridge.chr[0x0011]);

    mapper.chrBase = 8192;  // Writes follow the selected bank too.
    mapper.writeChr(0x0010, 0xDD);
    EXPECT_EQ(mapper.readChr(0x0010), 0xDD);
    mapper.chrBase = 0;
    EXPECT_EQ(mapper.readChr(0x0010), 0xEE);
}

TEST(Mapper, ChrAddressesStayInsideEightKilobytes) {
    Cartridge cartridge = makeCartridge(1, 2);
    TestMapper mapper(cartridge);
    EXPECT_EQ(mapper.readChr(0x1FFF), cartridge.chr[0x1FFF]);
    EXPECT_EQ(mapper.readChr(0x2000), cartridge.chr[0x0000]);
}
