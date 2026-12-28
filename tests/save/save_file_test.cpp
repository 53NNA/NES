#include "src/save/save_file.h"

#include <gtest/gtest.h>

#include "tests/save/temporary_folder.h"

namespace {

// Contains every byte value, which would catch treating the file as text.
std::vector<uint8_t> makeRam() {
    std::vector<uint8_t> ram(8192);
    for (size_t i = 0; i < ram.size(); i++) {
        ram[i] = i & 0xFF;
    }
    return ram;
}

}  // namespace

TEST(SaveFile, PathUsesTheRomsNameInTheSaveFolder) {
    EXPECT_EQ(savePathFor("roms/zelda.nes", "saves"), "saves/zelda.sav");
    EXPECT_EQ(savePathFor("zelda.nes", "saves"), "saves/zelda.sav");
    EXPECT_EQ(savePathFor("/games/nes/My Game v1.2.nes", "/home/me/saves"),
              "/home/me/saves/My Game v1.2.sav");
}

TEST(SaveFile, WhatIsWrittenCanBeReadBack) {
    TemporaryFolder folder;
    writeSaveFile(folder.path("game.sav"), makeRam());
    std::vector<uint8_t> ram(8192, 0);
    readSaveFile(folder.path("game.sav"), ram);
    EXPECT_EQ(ram, makeRam());
}

TEST(SaveFile, IsAPlainCopyOfTheMemory) {
    TemporaryFolder folder;
    writeSaveFile(folder.path("game.sav"), makeRam());
    EXPECT_EQ(folder.read("game.sav"), makeRam());
}

TEST(SaveFile, MissingFileLeavesTheMemoryAlone) {
    TemporaryFolder folder;
    std::vector<uint8_t> ram = makeRam();
    readSaveFile(folder.path("game.sav"), ram);
    EXPECT_EQ(ram, makeRam());
}

TEST(SaveFile, CreatesTheFolderAndLeavesNoTemporaryFile) {
    TemporaryFolder folder;
    writeSaveFile(folder.path("new/saves/game.sav"), makeRam());
    EXPECT_TRUE(folder.has("new/saves/game.sav"));
    EXPECT_FALSE(folder.has("new/saves/game.sav.tmp"));
}

TEST(SaveFile, ReplacesAnOlderSave) {
    TemporaryFolder folder;
    writeSaveFile(folder.path("game.sav"), std::vector<uint8_t>(8192, 0x11));
    writeSaveFile(folder.path("game.sav"), makeRam());
    EXPECT_EQ(folder.read("game.sav"), makeRam());
}

TEST(SaveFile, RejectsAFileOfTheWrongSizeAndKeepsBoth) {
    TemporaryFolder folder;
    for (size_t size : {0, 8191, 8193}) {
        SCOPED_TRACE(size);
        const std::vector<uint8_t> wrong(size, 0x11);
        folder.write("game.sav", wrong);
        std::vector<uint8_t> ram = makeRam();
        EXPECT_THROW(readSaveFile(folder.path("game.sav"), ram), SaveFileError);
        EXPECT_EQ(ram, makeRam());
        EXPECT_EQ(folder.read("game.sav"), wrong);
    }
}

TEST(SaveFile, FailedWriteKeepsTheOldSave) {
    TemporaryFolder folder;
    folder.write("game.sav", {1, 2, 3});
    // A folder in the way of the temporary file makes writing impossible.
    std::filesystem::create_directories(folder.path("game.sav.tmp"));
    EXPECT_THROW(writeSaveFile(folder.path("game.sav"), makeRam()), SaveFileError);
    EXPECT_EQ(folder.read("game.sav"), (std::vector<uint8_t>{1, 2, 3}));
}
