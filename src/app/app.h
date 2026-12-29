#pragma once

#include <SDL.h>

#include <string>

#include "src/app/frame_timer.h"
#include "src/app/speaker.h"
#include "src/app/window.h"
#include "src/console/console.h"

// The program that the player sees: a console, a window, a speaker and the keyboard.
class App {
  public:
    App(const std::string& romPath, const std::string& saveFolder);

    // Plays until the player closes the window or presses Escape.
    void run();

    // Handles the keys pressed since the last call, then plays and shows one
    // picture. Returns false once the player wants to stop.
    bool runFrame();

    // For tests
    Console& console();
    const Speaker& speaker() const;

  private:
    void handleKey(const SDL_KeyboardEvent& event);
    void saveNowAndThen();

    // The console comes first: if the game cannot be loaded, no window opens.
    Console console_;
    Window window_;
    Speaker speaker_;
    FrameTimer timer_;
    bool quit_ = false;
    int framesUntilSave_;
};
