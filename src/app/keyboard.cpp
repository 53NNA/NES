#include "src/app/keyboard.h"

std::optional<Button> buttonFor(SDL_Keycode key) {
    switch (key) {
        case SDLK_UP:
            return Button::Up;
        case SDLK_DOWN:
            return Button::Down;
        case SDLK_LEFT:
            return Button::Left;
        case SDLK_RIGHT:
            return Button::Right;
        case SDLK_x:
            return Button::A;
        case SDLK_z:
            return Button::B;
        case SDLK_RETURN:
            return Button::Start;
        case SDLK_RSHIFT:
            return Button::Select;
        default:
            return std::nullopt;
    }
}
