#include "src/cartridge/ines_header.h"

#include <gtest/gtest.h>

#include "tests/cartridge/expect_error.h"

class InesHeaderTest : public ::testing::Test {
  protected:
    InesHeader parse() { return parseInesHeader(bytes); }

    void expectParseError(const std::string& text) {
        expectError([this] { parse(); }, text);
    }

    // A valid header: 32 KB of PRG ROM, 8 KB of CHR ROM and nothing special.
    std::vector<uint8_t> bytes = {'N', 'E', 'S', 0x1A, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
};

TEST_F(InesHeaderTest, ReadsAPlainHeader) {
    InesHeader header = parse();
    EXPECT_EQ(header.prgRomSize, 32768u);
    EXPECT_EQ(header.chrRomSize, 8192u);
    EXPECT_EQ(header.prgRamSize, 8192u);
    EXPECT_EQ(header.mapperId, 0);
    EXPECT_EQ(header.mirroring, Mirroring::Horizontal);
    EXPECT_FALSE(header.hasBattery);
    EXPECT_FALSE(header.hasTrainer);
}

TEST_F(InesHeaderTest, ReadsTheLargestSizes) {
    bytes[4] = 255;
    bytes[5] = 255;
    bytes[8] = 255;
    InesHeader header = parse();
    EXPECT_EQ(header.prgRomSize, 255u * 16384u);
    EXPECT_EQ(header.chrRomSize, 255u * 8192u);
    EXPECT_EQ(header.prgRamSize, 255u * 8192u);
}

TEST_F(InesHeaderTest, EachFlagBitIsReadOnItsOwn) {
    bytes[6] = 0x01;
    EXPECT_EQ(parse().mirroring, Mirroring::Vertical);
    EXPECT_FALSE(parse().hasBattery);

    bytes[6] = 0x02;
    EXPECT_TRUE(parse().hasBattery);
    EXPECT_FALSE(parse().hasTrainer);
    EXPECT_EQ(parse().mirroring, Mirroring::Horizontal);

    bytes[6] = 0x04;
    EXPECT_TRUE(parse().hasTrainer);
    EXPECT_FALSE(parse().hasBattery);
}

TEST_F(InesHeaderTest, FourScreenWinsOverTheMirroringBit) {
    bytes[6] = 0x08;
    EXPECT_EQ(parse().mirroring, Mirroring::FourScreen);
    bytes[6] = 0x09;
    EXPECT_EQ(parse().mirroring, Mirroring::FourScreen);
}

TEST_F(InesHeaderTest, CombinesBothHalvesOfEveryMapperNumber) {
    for (int mapper = 0; mapper < 256; mapper++) {
        bytes[6] = (mapper & 0x0F) << 4;
        bytes[7] = mapper & 0xF0;
        EXPECT_EQ(parse().mapperId, mapper);
    }
}

TEST_F(InesHeaderTest, IgnoresJunkWrittenByOldTools) {
    const std::string junk = "DiskDude!";
    bytes[6] = 0x12;  // mapper 1, battery
    for (size_t i = 0; i < junk.size(); i++) {
        bytes[7 + i] = junk[i];
    }
    InesHeader header = parse();
    EXPECT_EQ(header.mapperId, 1);
    EXPECT_TRUE(header.hasBattery);
    EXPECT_EQ(header.prgRamSize, 8192u);
}

TEST_F(InesHeaderTest, IgnoresByte7WhenOnlyTheLastBytesAreJunk) {
    bytes[6] = 0x10;
    bytes[7] = 0x40;
    bytes[15] = '!';
    EXPECT_EQ(parse().mapperId, 1);
}

TEST_F(InesHeaderTest, RejectsFilesThatAreTooSmall) {
    bytes.resize(15);
    expectParseError("too small");
    bytes.clear();
    expectParseError("too small");
}

TEST_F(InesHeaderTest, RejectsAnyWrongMagicByte) {
    const std::vector<uint8_t> valid = bytes;
    for (int i = 0; i < 4; i++) {
        bytes = valid;
        bytes[i] ^= 0xFF;
        expectParseError("not a .nes file");
    }
}

TEST_F(InesHeaderTest, RejectsUnsupportedFormats) {
    bytes[7] = 0x08;
    expectParseError("NES 2.0");
    bytes[7] = 0x01;
    expectParseError("arcade");
    bytes[7] = 0x02;
    expectParseError("arcade");
}

TEST_F(InesHeaderTest, RejectsMissingPrgRom) {
    bytes[4] = 0;
    expectParseError("no program");
}
