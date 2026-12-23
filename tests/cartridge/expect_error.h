#pragma once

#include <gtest/gtest.h>

#include <functional>
#include <string>

#include "src/cartridge/cartridge_error.h"

// Checks that `action` fails for the reason we expect, not for some other one.
inline void expectError(const std::function<void()>& action, const std::string& expectedText) {
    try {
        action();
        ADD_FAILURE() << "expected an error containing: " << expectedText;
    } catch (const CartridgeError& error) {
        EXPECT_NE(std::string(error.what()).find(expectedText), std::string::npos)
            << "the error was: " << error.what();
    }
}
