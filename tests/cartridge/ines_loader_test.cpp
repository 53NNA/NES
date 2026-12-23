#include "src/cartridge/ines_loader.h"

#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>

#include "tests/cartridge/expect_error.h"

namespace {

constexpr size_t kHeaderSize = 16;
constexpr size_t kPrgBank = 16384;
constexpr size_t kChrBank = 8192;

// Makes a .nes file in memory. The first and last byte of each part have their
// own values, so a part that is cut in the wrong place is noticed.
std::vector<uint8_t> makeFile(uint8_t prgBanks, uint8_t chrBanks, uint8_t flags6 = 0) {
    std::vector<uint8_t> file = {'N', 'E', 'S', 0x1A, prgBanks, chrBanks, flags6, 0,
                                 0,   0,   0,   0,    0,        0,        0,      0};
    auto addPart = [&file](size_t size, uint8_t first, uint8_t middle, uint8_t last) {
        if (size == 0) {
            return;
        }
        size_t start = file.size();
        file.resize(start + size, middle);
        file[start] = first;
        file.back() = last;
    };
    bool hasTrainer = (flags6 & 0x04) != 0;
    addPart(hasTrainer ? 512 : 0, 0x71, 0x70, 0x72);
    addPart(prgBanks * kPrgBank, 0xA1, 0xA0, 0xA2);
    addPart(chrBanks * kChrBank, 0xC1, 0xC0, 0xC2);
    return file;
}

void expectPart(const std::vector<uint8_t>& part, size_t size, uint8_t first, uint8_t middle,
                uint8_t last) {
    ASSERT_EQ(part.size(), size);
    EXPECT_EQ(part.front(), first);
    EXPECT_EQ(part[1], middle);
    EXPECT_EQ(part[size - 2], middle);
    EXPECT_EQ(part.back(), last);
}

}  // namespace

TEST(InesLoader, ExtractsPrgAndChrRom) {
    Cartridge cartridge = parseInes(makeFile(2, 3));
    expectPart(cartridge.prgRom, 2 * kPrgBank, 0xA1, 0xA0, 0xA2);
    expectPart(cartridge.chr, 3 * kChrBank, 0xC1, 0xC0, 0xC2);
    EXPECT_FALSE(cartridge.chrIsRam);
}

TEST(InesLoader, AllocatesEmptyChrRamWhenThereIsNoChrRom) {
    Cartridge cartridge = parseInes(makeFile(1, 0));
    expectPart(cartridge.prgRom, kPrgBank, 0xA1, 0xA0, 0xA2);
    EXPECT_TRUE(cartridge.chrIsRam);
    EXPECT_EQ(cartridge.chr, std::vector<uint8_t>(8192, 0));
}

TEST(InesLoader, CopiesTheHeaderInformation) {
    std::vector<uint8_t> file = makeFile(1, 1, 0x43);  // battery, vertical
    file[7] = 0x10;
    file[8] = 4;
    Cartridge cartridge = parseInes(file);
    EXPECT_EQ(cartridge.mapperId, 0x14);
    EXPECT_EQ(cartridge.mirroring, Mirroring::Vertical);
    EXPECT_TRUE(cartridge.hasBattery);
    EXPECT_EQ(cartridge.prgRam, std::vector<uint8_t>(4 * 8192, 0));
}

TEST(InesLoader, PutsTheTrainerInPrgRam) {
    Cartridge cartridge = parseInes(makeFile(1, 1, 0x04));
    ASSERT_EQ(cartridge.prgRam.size(), 8192u);
    EXPECT_EQ(cartridge.prgRam[0x0FFF], 0x00);
    EXPECT_EQ(cartridge.prgRam[0x1000], 0x71);
    EXPECT_EQ(cartridge.prgRam[0x11FF], 0x72);
    EXPECT_EQ(cartridge.prgRam[0x1200], 0x00);
    // The ROMs come after the trainer, so they must have moved too.
    expectPart(cartridge.prgRom, kPrgBank, 0xA1, 0xA0, 0xA2);
    expectPart(cartridge.chr, kChrBank, 0xC1, 0xC0, 0xC2);
}

TEST(InesLoader, RejectsIncompleteFiles) {
    const std::vector<uint8_t> complete = makeFile(1, 1, 0x04);
    const std::vector<size_t> sizes = {
        kHeaderSize,                   // nothing after the header
        kHeaderSize + 511,             // stops inside the trainer
        kHeaderSize + 512 + kPrgBank,  // no CHR ROM
        complete.size() - 1,           // one byte short
    };
    for (size_t size : sizes) {
        SCOPED_TRACE(size);
        std::vector<uint8_t> cut(complete.begin(), complete.begin() + size);
        expectError([&cut] { parseInes(cut); }, "incomplete");
    }
}

TEST(InesLoader, IgnoresExtraBytesAtTheEnd) {
    std::vector<uint8_t> file = makeFile(1, 1);
    file.insert(file.end(), 128, 0xEE);
    Cartridge cartridge = parseInes(file);
    expectPart(cartridge.chr, kChrBank, 0xC1, 0xC0, 0xC2);
}

TEST(InesLoader, ReportsHeaderErrors) {
    std::vector<uint8_t> file = makeFile(1, 1);
    file[0] = 'X';
    expectError([&file] { parseInes(file); }, "not a .nes file");
}

TEST(InesLoader, LoadsAFileFromDisk) {
    const std::string path = ::testing::TempDir() + "ines_loader_test.nes";
    // Includes every byte value, which would catch reading the file as text.
    std::vector<uint8_t> file = makeFile(1, 1);
    for (int i = 0; i < 256; i++) {
        file[kHeaderSize + i] = i;
    }
    std::ofstream(path, std::ios::binary)
        .write(reinterpret_cast<const char*>(file.data()), file.size());

    Cartridge cartridge = loadInesFile(path);
    std::remove(path.c_str());

    EXPECT_EQ(cartridge.prgRom, parseInes(file).prgRom);
    EXPECT_EQ(cartridge.chr, parseInes(file).chr);
}

TEST(InesLoader, ReportsAMissingFile) {
    const std::string path = ::testing::TempDir() + "no_such_file.nes";
    expectError([&path] { loadInesFile(path); }, "cannot open " + path);
}
