// Uses the whole emulator the way a player does: load a game, press buttons and
// look at the picture.

#include <gtest/gtest.h>

#include <string>

#include "src/console/console.h"
#include "tests/end_to_end/picture.h"
#include "tests/roms/screen_text.h"
#include "tests/roms/test_rom_path.h"

namespace {

void runFrames(Console& console, int count) {
    for (int i = 0; i < count; i++) {
        console.runFrame();
    }
}

void pressButton(Console& console, Button button, int frames) {
    console.controller1().setButton(button, true);
    runFrames(console, frames);
    console.controller1().setButton(button, false);
    runFrames(console, 5);
}

// We looked at each of these pictures before writing down its checksum. If one
// changes on purpose, look at the saved picture before updating the number.
void expectPicture(Console& console, const std::string& name, uint32_t checksum) {
    uint32_t actual = pictureChecksum(console.frame());
    if (actual != checksum) {
        ADD_FAILURE() << name << " looks different. Its checksum is 0x" << std::hex << actual
                      << ". See " << savePicture(console.frame(), name);
    }
}

}  // namespace

// The menu of nestest: only a background.
TEST(EndToEnd, NestestShowsItsMenu) {
    Console console(testRomPath("other/nestest.nes"), ::testing::TempDir());
    runFrames(console, 60);
    EXPECT_NE(screenText(console).find("Run all tests"), std::string::npos);
    expectPicture(console, "nestest_menu", 0x5c3b7ee1);
}

// Pressing Start runs the tests, and the menu then shows OK next to each one.
TEST(EndToEnd, NestestPassesWhenStartedWithTheController) {
    Console console(testRomPath("other/nestest.nes"), ::testing::TempDir());
    runFrames(console, 60);
    pressButton(console, Button::Start, 5);
    runFrames(console, 120);

    std::string text = screenText(console);
    for (std::string name :
         {"Branch", "Flag", "Immediate", "Implied", "Stack", "Accumulator", "(Indirect,X)",
          "Zeropage", "Absolute", "(Indirect),Y", "Absolute,Y", "Zeropage,X", "Absolute,X"}) {
        EXPECT_NE(text.find("OK " + name + " tests"), std::string::npos) << name;
    }
    if (HasFailure()) {
        ADD_FAILURE() << "The screen says:\n" << text;
    }
    expectPicture(console, "nestest_passed", 0xff26bca1);
}

// All the colors, drawn by changing the palette in the middle of each line.
TEST(EndToEnd, FullPaletteShowsEveryColor) {
    Console console(testRomPath("full_palette/full_palette.nes"), ::testing::TempDir());
    runFrames(console, 60);
    expectPicture(console, "full_palette", 0x34ff3669);
}

// A greeting with text that scrolls at the bottom, and falling snow.
TEST(EndToEnd, SnowDemoScrolls) {
    Console console(testRomPath("other/snow.nes"), ::testing::TempDir());
    runFrames(console, 200);
    expectPicture(console, "snow_1", 0x45401e21);
    runFrames(console, 60);
    expectPicture(console, "snow_2", 0xa71904f2);
}

// Moves up to 64 sprites around.
TEST(EndToEnd, SpriteDemoMovesItsSprites) {
    Console console(testRomPath("spritecans-2011/spritecans.nes"), ::testing::TempDir());
    runFrames(console, 260);
    expectPicture(console, "spritecans", 0xf1284b0e);
}

// Changes the PPU's settings in the middle of lines. It draws stars where the
// change happens at the wrong moment.
TEST(EndToEnd, SettingsCanChangeInTheMiddleOfALine) {
    Console console(testRomPath("scanline/scanline.nes"), ::testing::TempDir());
    runFrames(console, 60);
    expectPicture(console, "scanline", 0xa5eeca85);
}

// Text that scrolls above a fixed part, and a moving sprite.
TEST(EndToEnd, TutorialSpriteFollowsTheController) {
    Console console(testRomPath("tutor/tutor.nes"), ::testing::TempDir());
    runFrames(console, 60);
    expectPicture(console, "tutor_start", 0xfceebbc5);
    int y = console.ppu().spriteMemory().at(0);
    pressButton(console, Button::Up, 20);
    EXPECT_LT(console.ppu().spriteMemory().at(0), y);
    expectPicture(console, "tutor_up", 0x480f0ca5);
}

// MMC1: a background that scrolls in all directions above a fixed part.
TEST(EndToEnd, Mmc1ScrollTestFollowsTheController) {
    Console console(testRomPath("scrolltest/scroll.nes"), ::testing::TempDir());
    runFrames(console, 60);
    expectPicture(console, "scroll_start", 0x1dd64c7a);
    pressButton(console, Button::Right, 21);
    expectPicture(console, "scroll_right", 0x4721c2c7);
}

// MMC3: a whole game. It interrupts the CPU at a line near the bottom, so that the
// score stays in place while the background scrolls.
TEST(EndToEnd, Mmc3GameCanBePlayed) {
    Console console(testRomPath("other/BladeBuster.nes"), ::testing::TempDir());
    runFrames(console, 600);
    expectPicture(console, "blade_buster_title", 0x05086231);
    pressButton(console, Button::Start, 10);
    runFrames(console, 300);
    expectPicture(console, "blade_buster_start", 0x5c758b05);
    pressButton(console, Button::Right, 40);
    pressButton(console, Button::A, 100);
    expectPicture(console, "blade_buster_playing", 0x9c540d87);
}

// AxROM: shows the contents of sprite memory on a single screen.
TEST(EndToEnd, AxromShowsASingleScreen) {
    Console console(testRomPath("other/oam3.nes"), ::testing::TempDir());
    runFrames(console, 60);
    EXPECT_EQ(console.ppu().memory().read(0x21E0), console.ppu().memory().read(0x2DE0));
    expectPicture(console, "oam3", 0x9e089889);
}
