#include "src/app/keyboard.h"

#include <gtest/gtest.h>

TEST(Keyboard, EveryButtonHasAKey) {
    EXPECT_EQ(buttonFor(SDLK_UP), Button::Up);
    EXPECT_EQ(buttonFor(SDLK_DOWN), Button::Down);
    EXPECT_EQ(buttonFor(SDLK_LEFT), Button::Left);
    EXPECT_EQ(buttonFor(SDLK_RIGHT), Button::Right);
    EXPECT_EQ(buttonFor(SDLK_x), Button::A);
    EXPECT_EQ(buttonFor(SDLK_z), Button::B);
    EXPECT_EQ(buttonFor(SDLK_RETURN), Button::Start);
    EXPECT_EQ(buttonFor(SDLK_RSHIFT), Button::Select);
}

TEST(Keyboard, OtherKeysDoNothing) {
    EXPECT_FALSE(buttonFor(SDLK_q).has_value());
    EXPECT_FALSE(buttonFor(SDLK_LSHIFT).has_value());
}
