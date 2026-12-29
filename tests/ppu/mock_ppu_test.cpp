#include "tests/ppu/mock_ppu.h"

#include <gtest/gtest.h>

TEST(MockPpu, RemembersTheLastWriteToEachRegister) {
    MockPpu ppu;
    for (int address = 0x2000; address <= 0x2007; address++) {
        EXPECT_EQ(ppu.lastWrite(address), 0);
    }
    for (int address = 0x2000; address <= 0x2007; address++) {
        ppu.write(address, address & 0xFF);
        ppu.write(address, (address & 0xFF) + 0x10);
    }
    for (int address = 0x2000; address <= 0x2007; address++) {
        EXPECT_EQ(ppu.lastWrite(address), (address & 0xFF) + 0x10);
    }
}

TEST(MockPpu, StatusIsWhateverTheTestChooses) {
    MockPpu ppu;
    EXPECT_EQ(ppu.read(0x2002), 0);
    ppu.setStatus(0x80);
    EXPECT_EQ(ppu.read(0x2002), 0x80);
    ppu.write(0x2002, 0x11);  // Programs cannot change it.
    EXPECT_EQ(ppu.read(0x2002), 0x80);
}

TEST(MockPpu, SpriteWritesMoveToTheNextByteAndWrap) {
    MockPpu ppu;
    ppu.write(0x2003, 0xFE);
    ppu.write(0x2004, 1);
    ppu.write(0x2004, 2);
    ppu.write(0x2004, 3);
    EXPECT_EQ(ppu.spriteMemory()[0xFE], 1);
    EXPECT_EQ(ppu.spriteMemory()[0xFF], 2);
    EXPECT_EQ(ppu.spriteMemory()[0x00], 3);
    EXPECT_EQ(ppu.spriteMemory()[0x01], 0);
}

TEST(MockPpu, SpriteReadsStayOnTheSameByte) {
    MockPpu ppu;
    ppu.write(0x2003, 0x10);
    ppu.write(0x2004, 0x42);
    ppu.write(0x2003, 0x10);
    EXPECT_EQ(ppu.read(0x2004), 0x42);
    EXPECT_EQ(ppu.read(0x2004), 0x42);
}

TEST(MockPpu, WriteOnlyRegistersReadAsZero) {
    MockPpu ppu;
    ppu.write(0x2000, 0xFF);
    EXPECT_EQ(ppu.read(0x2000), 0);
}
