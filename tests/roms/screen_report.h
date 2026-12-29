#pragma once

#include <gtest/gtest.h>

#include <string>

#include "src/console/console.h"
#include "tests/roms/screen_text.h"
#include "tests/roms/test_rom_path.h"

// For older test ROMs, which only write their results on the screen.

inline bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// Runs a ROM until it shows `passed` or `failed`, and checks which one it is.
inline void expectOnScreen(const std::string& name, const std::string& passed,
                           const std::string& failed) {
    constexpr int kTimeLimit = 30 * 60;  // in frames
    Console console(testRomPath(name), ::testing::TempDir());
    for (int frame = 0; frame < kTimeLimit; frame++) {
        console.runFrame();
        std::string text = screenText(console);
        if (contains(text, passed) || contains(text, failed)) {
            break;
        }
    }
    // It may still be writing, so give it a moment.
    for (int frame = 0; frame < 30; frame++) {
        console.runFrame();
    }
    std::string text = screenText(console);
    EXPECT_TRUE(contains(text, passed)) << name << " says:\n" << text;
}

// Some show a number: $01 for success, or the number of the problem.
inline void expectResult1(const std::string& name) { expectOnScreen(name, "$01", "$"); }
