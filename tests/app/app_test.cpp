// Runs the real app. SDL's "dummy" driver takes the place of the screen, so no
// window appears, and the tests put key presses in SDL's queue.

#include "src/app/app.h"

#include <gtest/gtest.h>

#include <string>

#include "tests/roms/screen_text.h"
#include "tests/roms/test_rom_path.h"

class AppTest : public ::testing::Test {
  protected:
    void sendKey(SDL_Keycode key, bool pressed) {
        SDL_Event event{};
        event.type = pressed ? SDL_KEYDOWN : SDL_KEYUP;
        event.key.keysym.sym = key;
        SDL_PushEvent(&event);
    }

    void runFrames(int count) {
        for (int i = 0; i < count; i++) {
            ASSERT_TRUE(app.runFrame());
        }
    }

    void pressKey(SDL_Keycode key) {
        sendKey(key, true);
        runFrames(5);
        sendKey(key, false);
        runFrames(5);
    }

    std::string text() { return screenText(app.console()); }

    bool shows(const std::string& part) { return text().find(part) != std::string::npos; }

    App app{testRomPath("other/nestest.nes"), ::testing::TempDir()};
};

TEST_F(AppTest, EnterStartsTheGame) {
    runFrames(60);
    EXPECT_FALSE(shows("OK Branch tests"));
    pressKey(SDLK_RETURN);
    runFrames(120);
    EXPECT_TRUE(shows("OK Branch tests")) << text();
}

TEST_F(AppTest, ArrowKeysMoveTheCursor) {
    runFrames(60);
    EXPECT_FALSE(shows("* -- Branch tests"));
    pressKey(SDLK_DOWN);
    EXPECT_TRUE(shows("* -- Branch tests")) << text();
}

TEST_F(AppTest, RResetsTheGame) {
    runFrames(60);
    pressKey(SDLK_RETURN);
    runFrames(120);
    pressKey(SDLK_r);
    runFrames(60);
    EXPECT_TRUE(shows("Run all tests")) << text();
    EXPECT_FALSE(shows("OK Branch tests")) << text();
}

TEST_F(AppTest, SendsTheSoundToTheSpeaker) {
    runFrames(5);
    EXPECT_GT(app.speaker().queuedSamples(), 0);
    EXPECT_TRUE(app.console().takeSamples().empty());
}

TEST_F(AppTest, EscapeQuits) {
    runFrames(10);
    sendKey(SDLK_ESCAPE, true);
    EXPECT_FALSE(app.runFrame());
}

TEST_F(AppTest, ClosingTheWindowEndsTheLoop) {
    SDL_Event event{};
    event.type = SDL_QUIT;
    SDL_PushEvent(&event);
    app.run();  // Would never return otherwise.
}

TEST(App, MissingGameIsAnError) {
    EXPECT_THROW(App("no_such_game.nes", ::testing::TempDir()), std::runtime_error);
}
