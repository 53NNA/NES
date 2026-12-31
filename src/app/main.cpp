#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>

#include "src/app/app.h"

int main(int argc, char** /*argv*/) {
    if (argc != 1) {
        std::cerr << "Put your games in the roms folder and choose one in the menu." << std::endl;
        return 1;
    }
    try {
        // `bazel run` starts programs in a folder of its own. Go back to the
        // project, where the roms and saves folders are.
        if (const char* folder = std::getenv("BUILD_WORKSPACE_DIRECTORY")) {
            std::filesystem::current_path(folder);
        }
        App app("roms", "saves");
        app.run();
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << std::endl;
        return 1;
    }
    return 0;
}
