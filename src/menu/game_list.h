#pragma once

#include <string>
#include <vector>

struct Game {
    std::string name;  // for the player: "zelda"
    std::string path;  // for the emulator: "roms/zelda.nes"
};

// Finds the .nes files in a folder, sorted by name. It does not look inside the
// folders in there. If the folder does not exist, there are no games.
std::vector<Game> findGames(const std::string& folder);
