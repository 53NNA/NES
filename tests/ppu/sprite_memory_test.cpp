#include "src/ppu/sprite_memory.h"

#include <gtest/gtest.h>

TEST(SpriteMemory, WritesMoveOnAndWrap) {
    SpriteMemory memory;
    memory.setAddress(0xFF);
    memory.write(0x11);
    memory.write(0x22);
    EXPECT_EQ(memory.at(0xFF), 0x11);
    EXPECT_EQ(memory.at(0x00), 0x22);
}

TEST(SpriteMemory, ReadsStayInPlace) {
    SpriteMemory memory;
    memory.write(0x11);
    memory.setAddress(0x00);
    EXPECT_EQ(memory.read(), 0x11);
    EXPECT_EQ(memory.read(), 0x11);
}

TEST(SpriteMemory, OnlyAttributeBytesHaveMissingBits) {
    SpriteMemory memory;
    for (int i = 0; i < 256; i++) {
        memory.write(0xFF);
    }
    for (int i = 0; i < 256; i++) {
        EXPECT_EQ(memory.at(i), i % 4 == 2 ? 0xE3 : 0xFF) << "address " << i;
    }
}
