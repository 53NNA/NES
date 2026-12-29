#include "src/ppu/ppu_memory.h"

#include <gtest/gtest.h>

#include <vector>

#include "src/mapper/mmc1.h"
#include "src/mapper/nrom.h"
#include "tests/mapper/test_cartridge.h"

namespace {

Cartridge cartridgeWith(Mirroring mirroring) {
    Cartridge cartridge = makeCartridge(1, 1);
    cartridge.mirroring = mirroring;
    return cartridge;
}

// Checks which nametables share memory. `blocks` gives each of the 4 a number;
// those with the same number must be the same memory at every address.
void expectNametables(Mirroring mirroring, const std::vector<int>& blocks) {
    Nrom mapper(cartridgeWith(mirroring));
    PpuMemory memory(mapper);
    for (int offset = 0; offset < 0x400; offset++) {
        for (int written = 0; written < 4; written++) {
            for (int i = 0; i < 4; i++) {
                memory.write(0x2000 + i * 0x400 + offset, 0);
            }
            memory.write(0x2000 + written * 0x400 + offset, 0xAB);
            for (int i = 0; i < 4; i++) {
                int expected = blocks[i] == blocks[written] ? 0xAB : 0;
                ASSERT_EQ(memory.read(0x2000 + i * 0x400 + offset), expected)
                    << "wrote nametable " << written << ", read " << i << ", offset " << offset;
            }
        }
    }
}

}  // namespace

TEST(PpuMemory, TilesComeFromTheCartridge) {
    Cartridge cartridge = makeCartridge(1, 1);
    Nrom mapper(cartridge);
    PpuMemory memory(mapper);
    for (int address = 0; address < 0x2000; address++) {
        ASSERT_EQ(memory.read(address), cartridge.chr[address]) << "address " << address;
    }
    memory.write(0x0010, 0xEE);  // This is ROM.
    EXPECT_EQ(memory.read(0x0010), cartridge.chr[0x0010]);
}

TEST(PpuMemory, TilesInRamCanBeWritten) {
    Cartridge cartridge = makeCartridge(1, 1);
    cartridge.chrIsRam = true;
    Nrom mapper(cartridge);
    PpuMemory memory(mapper);
    memory.write(0x1FFF, 0xEE);
    EXPECT_EQ(memory.read(0x1FFF), 0xEE);
}

TEST(PpuMemory, HorizontalMirroring) { expectNametables(Mirroring::Horizontal, {0, 0, 1, 1}); }

TEST(PpuMemory, VerticalMirroring) { expectNametables(Mirroring::Vertical, {0, 1, 0, 1}); }

TEST(PpuMemory, FourScreenMirroring) { expectNametables(Mirroring::FourScreen, {0, 1, 2, 3}); }

TEST(PpuMemory, OneScreenMirroring) {
    expectNametables(Mirroring::FirstScreen, {0, 0, 0, 0});
    expectNametables(Mirroring::SecondScreen, {0, 0, 0, 0});
}

TEST(PpuMemory, TheTwoSingleScreensAreDifferentMemory) {
    // The same screens that vertical mirroring shows next to each other.
    Mmc1 mapper(makeCartridge(2, 1));
    PpuMemory memory(mapper);
    auto setMirroring = [&](int value) {
        for (int bit = 0; bit < 5; bit++) {
            mapper.write(0x8000, value >> bit);
        }
    };
    setMirroring(2);  // vertical
    memory.write(0x2000, 0x11);
    memory.write(0x2400, 0x22);
    setMirroring(0);
    EXPECT_EQ(memory.read(0x2400), 0x11);
    setMirroring(1);
    EXPECT_EQ(memory.read(0x2000), 0x22);
}

TEST(PpuMemory, EveryNametableByteIsSeparate) {
    Nrom mapper(cartridgeWith(Mirroring::Vertical));
    PpuMemory memory(mapper);
    for (int i = 0; i < 0x800; i++) {
        memory.write(0x2000 + i, i % 251);
    }
    for (int i = 0; i < 0x800; i++) {
        ASSERT_EQ(memory.read(0x2000 + i), i % 251) << "offset " << i;
    }
}

TEST(PpuMemory, NametablesRepeatAt3000) {
    Nrom mapper(cartridgeWith(Mirroring::Vertical));
    PpuMemory memory(mapper);
    for (int address = 0x3000; address < 0x3F00; address++) {
        memory.write(address, address % 251);
        ASSERT_EQ(memory.read(address - 0x1000), address % 251) << "address " << address;
    }
}

TEST(PpuMemory, PalettesRepeatEvery32Bytes) {
    Nrom mapper(cartridgeWith(Mirroring::Vertical));
    PpuMemory memory(mapper);
    for (int i = 0; i < 16; i++) {
        memory.write(0x3F00 + i, i + 1);
    }
    for (int i = 17; i < 32; i++) {
        if (i % 4 != 0) {
            memory.write(0x3F00 + i, i + 1);
        }
    }
    for (int address = 0x3F00; address <= 0x3FFF; address++) {
        int index = address % 32;
        // The first color of each sprite palette is shared with the background.
        int source = index % 4 == 0 ? index % 16 : index;
        ASSERT_EQ(memory.read(address), source + 1) << "address " << address;
    }
}

TEST(PpuMemory, SharedPaletteColorsWorkInBothDirections) {
    Nrom mapper(cartridgeWith(Mirroring::Vertical));
    PpuMemory memory(mapper);
    for (int offset : {0x0, 0x4, 0x8, 0xC}) {
        memory.write(0x3F10 + offset, 0x21);
        EXPECT_EQ(memory.read(0x3F00 + offset), 0x21);
        memory.write(0x3F00 + offset, 0x12);
        EXPECT_EQ(memory.read(0x3F10 + offset), 0x12);
    }
}

TEST(PpuMemory, ColorsHaveSixBits) {
    Nrom mapper(cartridgeWith(Mirroring::Vertical));
    PpuMemory memory(mapper);
    memory.write(0x3F01, 0xFF);
    EXPECT_EQ(memory.read(0x3F01), 0x3F);
}

TEST(PpuMemory, AddressesWrapAt4000) {
    Cartridge cartridge = makeCartridge(1, 1);
    Nrom mapper(cartridge);
    PpuMemory memory(mapper);
    EXPECT_EQ(memory.read(0x4005), cartridge.chr[5]);
    memory.write(0x6000, 0x42);
    EXPECT_EQ(memory.read(0x2000), 0x42);
}
