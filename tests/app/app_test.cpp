// Runs the real app. SDL's "dummy" driver takes the place of the screen, so no
// window appears, and the tests put key presses in SDL's queue.

#include "src/app/app.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "tests/roms/screen_text.h"
#include "tests/roms/test_rom_path.h"
#include "tests/save/temporary_folder.h"

namespace {

// A game with a battery. It adds 1 to $6000, which the battery keeps, and then
// loops forever.
std::vector<uint8_t> makeCountingGame() {
    std::vector<uint8_t> file = {'N', 'E', 'S', 0x1A, 1, 0, 0x02, 0, 0, 0, 0, 0, 0, 0, 0, 0};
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

class AppTest : public ::testing::Test {
  protected:
    AppTest() {
        folder.write("roms/1 broken.nes", {'n', 'o'});
        folder.write("roms/2 counting.nes", makeCountingGame());
        std::filesystem::copy_file(testRomPath("other/nestest.nes"),
                                   folder.path("roms/3 nestest.nes"));
        openApp();
        pressKey(SDLK_x);  // skips the animation
    }

    // Opens the app from the beginning, after closing the one that was open. There
    // can only be one window at a time.
    void openApp() {
        app.reset();
        app = std::make_unique<App>(folder.path("roms"), folder.path("saves"));
    }

    void sendKey(SDL_Keycode key, bool pressed, bool repeat = false) {
        SDL_Event event{};
        event.type = pressed ? SDL_KEYDOWN : SDL_KEYUP;
        event.key.keysym.sym = key;
        event.key.repeat = repeat ? 1 : 0;
        SDL_PushEvent(&event);
    }

    void runFrames(int count) {
        for (int i = 0; i < count; i++) {
            ASSERT_TRUE(app->runFrame());
        }
    }

    void pressKey(SDL_Keycode key) {
        sendKey(key, true);
        runFrames(5);
        sendKey(key, false);
        runFrames(5);
    }

    // Starts from the top of the menu.
    void startNestest() {
        pressKey(SDLK_DOWN);
        pressKey(SDLK_DOWN);
        pressKey(SDLK_z);
        ASSERT_TRUE(app->isPlaying()) << app->menu().message();
    }

    // Presses Start and Select together.
    void goBack() {
        sendKey(SDLK_RETURN, true);
        runFrames(2);
        sendKey(SDLK_RSHIFT, true);
        runFrames(2);
        sendKey(SDLK_RETURN, false);
        sendKey(SDLK_RSHIFT, false);
        runFrames(2);
    }

    std::string windowTitle() { return SDL_GetWindowTitle(SDL_GetWindowFromID(1)); }

    std::string text() { return screenText(app->console()); }

    bool shows(const std::string& part) { return text().find(part) != std::string::npos; }

    TemporaryFolder folder;
    std::unique_ptr<App> app;
};

TEST_F(AppTest, EnterStartsTheGame) {
    startNestest();
    runFrames(60);
    EXPECT_FALSE(shows("OK Branch tests"));
    pressKey(SDLK_RETURN);
    runFrames(120);
    EXPECT_TRUE(shows("OK Branch tests")) << text();
}

TEST_F(AppTest, ArrowKeysMoveTheCursor) {
    startNestest();
    runFrames(60);
    EXPECT_FALSE(shows("* -- Branch tests"));
    pressKey(SDLK_DOWN);
    EXPECT_TRUE(shows("* -- Branch tests")) << text();
}

TEST_F(AppTest, SendsTheSoundToTheSpeaker) {
    startNestest();
    runFrames(5);
    EXPECT_GT(app->speaker().queuedSamples(), 0);
    EXPECT_TRUE(app->console().takeSamples().empty());
}

TEST_F(AppTest, ClosingTheWindowEndsTheLoop) {
    startNestest();
    SDL_Event event{};
    event.type = SDL_QUIT;
    SDL_PushEvent(&event);
    app->run();  // Would never return otherwise.
}

TEST_F(AppTest, AnimationComesFirstAndEndsByItself) {
    openApp();
    runFrames(1);
    EXPECT_TRUE(app->isShowingSplash());
    runFrames(300);
    EXPECT_FALSE(app->isShowingSplash());
    EXPECT_FALSE(app->isPlaying());
}

TEST_F(AppTest, KeyThatSkipsTheAnimationDoesNothingElse) {
    openApp();
    runFrames(1);
    sendKey(SDLK_DOWN, false);  // Only pressing a key counts, not letting go.
    runFrames(1);
    EXPECT_TRUE(app->isShowingSplash());
    pressKey(SDLK_DOWN);
    EXPECT_FALSE(app->isShowingSplash());
    EXPECT_EQ(app->menu().selected()->name, "1 broken");
}

TEST_F(AppTest, MenuStartsAtTheFirstGame) {
    runFrames(3);
    EXPECT_FALSE(app->isPlaying());
    EXPECT_EQ(app->menu().selected()->name, "1 broken");
    EXPECT_EQ(windowTitle(), "NES");
}

TEST_F(AppTest, ArrowKeysAndBChooseAGame) {
    pressKey(SDLK_UP);  // from the first game to the last
    pressKey(SDLK_z);
    ASSERT_TRUE(app->isPlaying());
    EXPECT_EQ(windowTitle(), "NES - 3 nestest");
    runFrames(60);
    EXPECT_TRUE(shows("Run all tests")) << text();
}

TEST_F(AppTest, OnlyThe8ButtonsDoAnything) {
    const SDL_Keycode kOthers[] = {SDLK_ESCAPE, SDLK_r, SDLK_b, SDLK_LSHIFT, SDLK_SPACE};
    openApp();
    for (SDL_Keycode key : kOthers) {
        pressKey(key);
    }
    EXPECT_TRUE(app->isShowingSplash());

    pressKey(SDLK_x);
    pressKey(SDLK_UP);
    for (SDL_Keycode key : kOthers) {
        pressKey(key);
    }
    EXPECT_FALSE(app->isPlaying());
    EXPECT_EQ(app->menu().selected()->name, "3 nestest");

    pressKey(SDLK_z);
    pressKey(SDLK_RETURN);
    runFrames(120);
    for (SDL_Keycode key : kOthers) {
        pressKey(key);
    }
    ASSERT_TRUE(app->isPlaying());
    EXPECT_TRUE(shows("OK Branch tests")) << text();
}

TEST_F(AppTest, HoldingAnArrowKeyKeepsMoving) {
    sendKey(SDLK_DOWN, true);
    sendKey(SDLK_DOWN, true, true);
    runFrames(1);
    EXPECT_EQ(app->menu().selected()->name, "3 nestest");
}

TEST_F(AppTest, StartAndSelectGoBackToTheMenu) {
    startNestest();
    folder.write("roms/0 new.nes", makeCountingGame());
    goBack();
    EXPECT_FALSE(app->isPlaying());
    EXPECT_EQ(windowTitle(), "NES");
    EXPECT_EQ(app->menu().selected()->name, "3 nestest");

    // Another game can start now, even the one that was added in the meantime.
    pressKey(SDLK_DOWN);
    pressKey(SDLK_z);
    ASSERT_TRUE(app->isPlaying());
    EXPECT_EQ(windowTitle(), "NES - 0 new");
}

TEST_F(AppTest, StartOrSelectAloneStaysInTheGame) {
    startNestest();
    pressKey(SDLK_RETURN);
    pressKey(SDLK_RSHIFT);  // Not at the same time: Enter was let go before.
    pressKey(SDLK_RETURN);
    EXPECT_TRUE(app->isPlaying());
}

TEST_F(AppTest, StartAndSelectWorkInEitherOrder) {
    startNestest();
    sendKey(SDLK_RSHIFT, true);
    runFrames(5);
    sendKey(SDLK_RETURN, true);
    runFrames(1);
    EXPECT_FALSE(app->isPlaying());

    // Still holding them does not affect the menu or the next game.
    pressKey(SDLK_z);
    EXPECT_TRUE(app->isPlaying());
}

TEST_F(AppTest, BrokenGameShowsWhy) {
    pressKey(SDLK_z);
    EXPECT_FALSE(app->isPlaying());
    EXPECT_NE(app->menu().message().find("too small to be a .nes file"), std::string::npos)
        << app->menu().message();

    // Once the file is repaired, the game starts and the message is gone.
    folder.write("roms/1 broken.nes", makeCountingGame());
    pressKey(SDLK_z);
    EXPECT_TRUE(app->isPlaying());
    goBack();
    EXPECT_EQ(app->menu().message(), "");
}

TEST_F(AppTest, GoingBackSavesTheGame) {
    pressKey(SDLK_DOWN);
    for (int times = 1; times <= 3; times++) {
        pressKey(SDLK_z);
        ASSERT_TRUE(app->isPlaying());
        EXPECT_EQ(app->console().bus().read(0x6000), times);
        goBack();
        ASSERT_TRUE(folder.has("saves/2 counting.sav"));
        EXPECT_EQ(folder.read("saves/2 counting.sav")[0], times);
    }
}

TEST_F(AppTest, ShowsWhenSavingFails) {
    folder.write("saves", {1});  // A file is in the way of the folder.
    pressKey(SDLK_DOWN);
    pressKey(SDLK_z);
    ASSERT_TRUE(app->isPlaying()) << app->menu().message();
    goBack();
    EXPECT_FALSE(app->isPlaying());
    EXPECT_NE(app->menu().message().find("Not saved"), std::string::npos);
}

TEST(App, WorksWithoutGames) {
    App app("no_such_folder", ::testing::TempDir());
    SDL_Event event{};
    event.type = SDL_KEYDOWN;
    event.key.keysym.sym = SDLK_z;
    SDL_PushEvent(&event);  // skips the animation
    SDL_PushEvent(&event);
    EXPECT_TRUE(app.runFrame());
    EXPECT_FALSE(app.isShowingSplash());
    EXPECT_FALSE(app.isPlaying());
}
