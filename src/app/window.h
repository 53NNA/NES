#pragma once

#include <SDL.h>

#include <stdexcept>
#include <string>

#include "src/ppu/frame.h"

class WindowError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// A window that shows the picture of the NES, made with SDL.
class Window {
  public:
    // Throws a WindowError if the window cannot be opened.
    explicit Window(const std::string& title);
    ~Window();

    // There is only one, and it must be closed exactly once.
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void setTitle(const std::string& title);

    void show(const Frame& frame);

  private:
    void open(const std::string& title);
    void close();

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;  // draws in the window
    SDL_Texture* texture_ = nullptr;    // our picture, in the graphics card
};
