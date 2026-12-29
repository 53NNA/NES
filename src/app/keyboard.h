#pragma once

#include <SDL.h>

#include <optional>

#include "src/io/controller.h"

// Which button of controller 1 a key stands for. Empty if it is not one of ours.
std::optional<Button> buttonFor(SDL_Keycode key);
