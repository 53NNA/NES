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
            if (isShowingSplash()) {
                handleSplashKey(event.key);
            } else if (isPlaying()) {
                handleGameKey(event.key);
            } else {
                handleMenuKey(event.key);
            }
        }
    }
    if (quit_) {
        return false;
    }

    if (isShowingSplash()) {
        window_.show(splash_.draw());
        splash_.advance();
    } else if (isPlaying()) {
        console_->runFrame();
        window_.show(console_->frame());
        speaker_.play(console_->takeSamples());
        saveNowAndThen();
    } else {
        window_.show(menu_.draw());
    }
    return true;
}

// The emulator must work with only the 8 buttons of a controller, so no other keys
// do anything.

void App::handleSplashKey(const SDL_KeyboardEvent& event) {
    if (event.type == SDL_KEYDOWN && buttonFor(event.keysym.sym).has_value()) {
        splash_.skip();
    }
}

void App::handleMenuKey(const SDL_KeyboardEvent& event) {
    if (event.type != SDL_KEYDOWN) {
        return;
    }
    // While a key is held, the computer keeps sending it. That is useful for moving
    // through a long list, but B should count only once.
    bool firstPress = event.repeat == 0;
    std::optional<Button> button = buttonFor(event.keysym.sym);
    if (button == Button::Up) {
        menu_.moveUp();
    } else if (button == Button::Down) {
        menu_.moveDown();
    } else if (button == Button::B && firstPress) {
        startGame();
    }
}

void App::handleGameKey(const SDL_KeyboardEvent& event) {
    std::optional<Button> button = buttonFor(event.keysym.sym);
    if (!button.has_value()) {
        return;
    }
    Controller& controller = console_->controller1();
    controller.setButton(*button, event.type == SDL_KEYDOWN);
    if (controller.isPressed(Button::Start) && controller.isPressed(Button::Select)) {
        backToMenu();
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

bool App::isShowingSplash() const { return !splash_.finished(); }

bool App::isPlaying() const { return console_ != nullptr; }

Console& App::console() { return *console_; }

const Menu& App::menu() const { return menu_; }

const Speaker& App::speaker() const { return speaker_; }
