#include "src/app/app.h"

#include <exception>
#include <iostream>
#include <optional>

#include "src/app/keyboard.h"
#include "src/menu/game_list.h"
#include "src/save/save_file.h"

namespace {

constexpr int kFramesBetweenSaves = 5 * 60;  // about 5 seconds
constexpr char kTitle[] = "NES";

}  // namespace

App::App(const std::string& romFolder, const std::string& saveFolder)
    : romFolder_(romFolder), saveFolder_(saveFolder), window_(kTitle) {
    menu_.setGames(findGames(romFolder_));
}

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
            if (isPlaying()) {
                handleGameKey(event.key);
            } else {
                handleMenuKey(event.key);
            }
        }
    }
    if (quit_) {
        return false;
    }

    if (isPlaying()) {
        console_->runFrame();
        window_.show(console_->frame());
        speaker_.play(console_->takeSamples());
        saveNowAndThen();
    } else {
        window_.show(menu_.draw());
    }
    return true;
}

void App::handleMenuKey(const SDL_KeyboardEvent& event) {
    if (event.type != SDL_KEYDOWN) {
        return;
    }
    // While a key is held, the computer keeps sending it. That is useful for moving
    // through a long list. But holding Escape to leave a game must not also close
    // the menu.
    bool firstPress = event.repeat == 0;
    SDL_Keycode key = event.keysym.sym;
    if (key == SDLK_UP) {
        menu_.moveUp();
    } else if (key == SDLK_DOWN) {
        menu_.moveDown();
    } else if (key == SDLK_b && firstPress) {
        startGame();
    } else if (key == SDLK_ESCAPE && firstPress) {
        quit_ = true;
    }
}

void App::handleGameKey(const SDL_KeyboardEvent& event) {
    SDL_Keycode key = event.keysym.sym;
    bool pressed = event.type == SDL_KEYDOWN;
    bool firstPress = pressed && event.repeat == 0;

    if (std::optional<Button> button = buttonFor(key)) {
        console_->controller1().setButton(*button, pressed);
    } else if (firstPress && key == SDLK_ESCAPE) {
        backToMenu();
    } else if (firstPress && key == SDLK_r) {
        console_->reset();
    }
}

void App::startGame() {
    const Game* game = menu_.selected();
    if (game == nullptr) {
        return;
    }
    menu_.setMessage("");
    try {
        console_ = std::make_unique<Console>(game->path, saveFolder_);
    } catch (const std::exception& error) {
        menu_.setMessage(std::string("Cannot start: ") + error.what());
        return;
    }
    framesUntilSave_ = kFramesBetweenSaves;
    window_.setTitle(std::string(kTitle) + " - " + game->name);
}

void App::backToMenu() {
    // The console would also save by itself, but then we could not show a problem.
    try {
        console_->saveGame();
    } catch (const SaveFileError& error) {
        menu_.setMessage(std::string("Not saved: ") + error.what());
    }
    console_.reset();
    window_.setTitle(kTitle);
    menu_.setGames(findGames(romFolder_));  // There may be new ones.
}

// The console saves when it is switched off. Saving in between as well means that
// a crash or an empty battery costs only a few seconds of progress.
void App::saveNowAndThen() {
    framesUntilSave_--;
    if (framesUntilSave_ > 0) {
        return;
    }
    framesUntilSave_ = kFramesBetweenSaves;
    try {
        console_->saveGame();
    } catch (const SaveFileError& error) {
        std::cerr << "Could not save, will try again: " << error.what() << std::endl;
    }
}

bool App::isPlaying() const { return console_ != nullptr; }

Console& App::console() { return *console_; }

const Menu& App::menu() const { return menu_; }

const Speaker& App::speaker() const { return speaker_; }
