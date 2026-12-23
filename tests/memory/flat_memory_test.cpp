#include "src/memory/flat_memory.h"

#include <gtest/gtest.h>

TEST(FlatMemory, StartsZeroed) {
    FlatMemory memory;
    EXPECT_EQ(memory.read(0x0000), 0);
    EXPECT_EQ(memory.read(0xFFFF), 0);
}

TEST(FlatMemory, KeepsEachByteSeparately) {
    FlatMemory memory;
    memory.write(0x0000, 0x11);
    memory.write(0x1234, 0x22);
    memory.write(0xFFFF, 0x33);
    EXPECT_EQ(memory.read(0x0000), 0x11);
    EXPECT_EQ(memory.read(0x1234), 0x22);
    EXPECT_EQ(memory.read(0xFFFF), 0x33);
    EXPECT_EQ(memory.read(0x1235), 0);
}
