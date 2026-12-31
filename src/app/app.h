#pragma once

#include <SDL.h>

#include <memory>
#include <string>

#include "src/app/frame_timer.h"
#include "src/app/speaker.h"
#include "src/app/window.h"
#include "src/console/console.h"
#include "src/menu/menu.h"
#include "src/menu/splash.h"

// The program that the player sees: a window, a speaker and the keyboard. It shows
// a short animation and then a menu of games, and connects a console to them while a game is
// running.
class App {
  public:
    App(const std::string& romFolder, const std::string& saveFolder);

    // Goes on until the player closes the window.
    void run();

    // Handles the keys pressed since the last call, then shows one picture of the
    // animation, the menu or the game. Returns false once the player wants to stop.
    bool runFrame();

    // For tests
    bool isShowingSplash() const;
    bool isPlaying() const;
    Console& console();  // only while a game is running
    const Menu& menu() const;
    const Speaker& speaker() const;

  private:
    void handleSplashKey(const SDL_KeyboardEvent& event);
    void handleMenuKey(const SDL_KeyboardEvent& event);
    void handleGameKey(const SDL_KeyboardEvent& event);
    void startGame();
    void backToMenu();
    void saveNowAndThen();

    std::string romFolder_;
    std::string saveFolder_;
    Splash splash_;
    Menu menu_;
    std::unique_ptr<Console> console_;  // empty while the menu is open
    Window window_;
    Speaker speaker_;
    FrameTimer timer_;
    bool quit_ = false;
    int framesUntilSave_ = 0;
};
