#include "src/app/app.h"

#include <iostream>
#include <optional>

#include "src/app/keyboard.h"
#include "src/save/save_file.h"

namespace {

constexpr int kFramesBetweenSaves = 5 * 60;  // about 5 seconds

}  // namespace

App::App(const std::string& romPath, const std::string& saveFolder)
    : console_(romPath, saveFolder),
      window_("NES - " + romPath),
      framesUntilSave_(kFramesBetweenSaves) {}

void App::run() {
    while (runFrame()) {
        timer_.wait();
    }
}

bool App::runFrame() {
    SDL_Event event;
    while (SDL_PollEvent(&event) != 0) {
        if (event.type == SDL_QUIT) {
            quit_ = true;
        } else if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
            handleKey(event.key);
        }
    }
    if (quit_) {
        return false;
    }

    console_.runFrame();
    window_.show(console_.frame());
    speaker_.play(console_.takeSamples());
    saveNowAndThen();
    return true;
}

void App::handleKey(const SDL_KeyboardEvent& event) {
    SDL_Keycode key = event.keysym.sym;
    bool pressed = event.type == SDL_KEYDOWN;

    if (std::optional<Button> button = buttonFor(key)) {
        console_.controller1().setButton(*button, pressed);
    } else if (pressed && key == SDLK_ESCAPE) {
        quit_ = true;
    } else if (pressed && key == SDLK_r && event.repeat == 0) {
        console_.reset();
    }
}

// The console saves when the program ends. Saving in between as well means that
// a crash or an empty battery costs only a few seconds of progress.
void App::saveNowAndThen() {
    framesUntilSave_--;
    if (framesUntilSave_ > 0) {
        return;
    }
    framesUntilSave_ = kFramesBetweenSaves;
    try {
        console_.saveGame();
    } catch (const SaveFileError& error) {
        std::cerr << "Could not save, will try again: " << error.what() << std::endl;
    }
}

Console& App::console() { return console_; }

const Speaker& App::speaker() const { return speaker_; }
