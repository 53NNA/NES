// Saving and loading progress, using whole consoles and real files.

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "src/console/console.h"
#include "src/save/save_file.h"
#include "tests/save/temporary_folder.h"

namespace {

// A .nes file whose program adds 1 to $6000, the first byte of the memory that
// a battery keeps, and then loops forever.
std::vector<uint8_t> makeRom(bool hasBattery) {
    uint8_t flags = hasBattery ? 0x02 : 0x00;
    std::vector<uint8_t> file = {'N', 'E', 'S', 0x1A, 1, 0, flags, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    std::vector<uint8_t> prg(16384, 0);
    const std::vector<uint8_t> program = {
        0xEE, 0x00, 0x60,  //       INC $6000
        0x4C, 0x03, 0x80,  // loop: JMP loop
    };
    std::copy(program.begin(), program.end(), prg.begin());
    prg[0x3FFD] = 0x80;  // The reset address is $8000.
    file.insert(file.end(), prg.begin(), prg.end());
    return file;
}

}  // namespace

class ConsoleSaveTest : public ::testing::Test {
  protected:
    void SetUp() override {
        folder.write("roms/battery.nes", makeRom(true));
        folder.write("roms/plain.nes", makeRom(false));
    }

    // Switches a console on, runs the INC, and switches it off again. Returns
    // the value at $6000 just before switching off.
    int play(const std::string& rom) {
        Console console(folder.path("roms/" + rom), folder.path("saves"));
        console.step();
        return console.bus().read(0x6000);
    }

    TemporaryFolder folder;
};

TEST_F(ConsoleSaveTest, ProgressIsKeptWithABattery) {
    EXPECT_EQ(play("battery.nes"), 1);
    EXPECT_EQ(play("battery.nes"), 2);
    EXPECT_EQ(play("battery.nes"), 3);
}

TEST_F(ConsoleSaveTest, ProgressIsLostWithoutABattery) {
    EXPECT_EQ(play("plain.nes"), 1);
    EXPECT_EQ(play("plain.nes"), 1);
    EXPECT_FALSE(folder.has("saves"));
}

TEST_F(ConsoleSaveTest, SaveGoesInTheSaveFolderUnderTheRomsName) {
    play("battery.nes");
    std::vector<uint8_t> expected(8192, 0);
    expected[0] = 1;
    EXPECT_EQ(folder.read("saves/battery.sav"), expected);
    EXPECT_FALSE(folder.has("roms/battery.sav"));
}

TEST_F(ConsoleSaveTest, GamesDoNotShareSaves) {
    folder.write("roms/other.nes", makeRom(true));
    play("battery.nes");
    EXPECT_EQ(play("other.nes"), 1);
    EXPECT_EQ(play("battery.nes"), 2);
}

TEST_F(ConsoleSaveTest, SaveGameWritesWithoutSwitchingOff) {
    Console console(folder.path("roms/battery.nes"), folder.path("saves"));
    console.saveGame();
    EXPECT_FALSE(folder.has("saves/battery.sav"));  // Nothing has changed yet.

    console.step();
    console.saveGame();
    EXPECT_EQ(folder.read("saves/battery.sav")[0], 1);

    // Nothing changed since then, so the file is not written again.
    std::filesystem::remove(folder.path("saves/battery.sav"));
    console.saveGame();
    EXPECT_FALSE(folder.has("saves/battery.sav"));
}

TEST_F(ConsoleSaveTest, ResetKeepsProgress) {
    Console console(folder.path("roms/battery.nes"), folder.path("saves"));
    console.step();
    console.reset();
    EXPECT_EQ(console.bus().read(0x6000), 1);
}

TEST_F(ConsoleSaveTest, RefusesToStartWithABadSaveAndLeavesItAlone) {
    const std::vector<uint8_t> bad = {1, 2, 3};
    folder.write("saves/battery.sav", bad);
    EXPECT_THROW(play("battery.nes"), SaveFileError);
    EXPECT_EQ(folder.read("saves/battery.sav"), bad);
}

TEST_F(ConsoleSaveTest, IgnoresSaveFilesForGamesWithoutABattery) {
    folder.write("saves/plain.sav", {1, 2, 3});
    EXPECT_EQ(play("plain.nes"), 1);
    EXPECT_EQ(folder.read("saves/plain.sav"), (std::vector<uint8_t>{1, 2, 3}));
}

TEST_F(ConsoleSaveTest, FailingToSaveIsReportedButDoesNotCrash) {
    folder.write("saves", {});  // A file where the folder should be.
    Console console(folder.path("roms/battery.nes"), folder.path("saves"));
    console.step();
    EXPECT_THROW(console.saveGame(), SaveFileError);
    // The destructor tries again, fails, and only prints a message.
}
