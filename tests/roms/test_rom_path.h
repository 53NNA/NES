#pragma once

#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>

// Finds a test ROM that Bazel downloaded. The BUILD file passes in the location
// of a file that sits in the same folder as the ROMs.
inline std::string testRomPath(const std::string& name) {
    const char* folderFile = std::getenv("TEST_ROM_FOLDER_FILE");
    if (folderFile == nullptr) {
        throw std::runtime_error("run this test with Bazel, which knows where the ROMs are");
    }
    return (std::filesystem::path(folderFile).parent_path() / name).string();
}
