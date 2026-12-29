#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>

#include "src/app/app.h"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: bazel run //src/app:nes -- roms/game.nes" << std::endl;
        return 1;
    }
    try {
        // `bazel run` starts programs in a folder of its own. Go back to where
        // the player typed the command, so that "roms/game.nes" can be found.
        if (const char* folder = std::getenv("BUILD_WORKING_DIRECTORY")) {
            std::filesystem::current_path(folder);
        }
        App app(argv[1], "saves");
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << std::endl;
        return 1;
    }
    return 0;
}
