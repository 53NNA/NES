#pragma once

#include <istream>
#include <string>
#include <vector>

#include "src/console/console.h"
#include "src/io/controller.h"

// Holds one button from frame `first` up to, but not including, frame `last`.
struct ButtonPress {
    Button button;
    int first;
    int last;
};

// A recorded way to play a game, so that every run does exactly the same.
//
// It is read from a text file, such as games/smb.txt:
//
//   rom smb.nes               the file in the roms folder
//   setup 400                 frames to skip, until the game itself has started
//   press Start 100 105       hold Start from frame 100 to 105
//   repeat A 400 4000 60 20   from frame 400 to 4000, every 60 frames, hold A for 20
//   # a comment
struct Scenario {
    std::string rom;
    int setupFrames = 0;
    std::vector<ButtonPress> presses;

    // Sets all 8 buttons of controller 1 to how they should be in this frame.
    void pressButtons(Console& console, int frame) const;
};

// Both throw std::runtime_error if something is wrong with the text.
Scenario parseScenario(std::istream& text);
Scenario loadScenario(const std::string& path);

// All scenarios in a folder, sorted by name, as full paths.
std::vector<std::string> findScenarios(const std::string& folder);
