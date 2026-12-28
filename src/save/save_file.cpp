#include "src/save/save_file.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>

namespace fs = std::filesystem;

std::string savePathFor(const std::string& romPath, const std::string& saveFolder) {
    std::string name = fs::path(romPath).stem().string();  // without folder and ".nes"
    return (fs::path(saveFolder) / (name + ".sav")).string();
}

void readSaveFile(const std::string& path, std::vector<uint8_t>& ram) {
    if (!fs::exists(path)) {
        return;
    }
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        throw SaveFileError("cannot open the save file " + path);
    }
    std::vector<uint8_t> contents{std::istreambuf_iterator<char>(stream),
                                  std::istreambuf_iterator<char>()};
    if (contents.size() != ram.size()) {
        throw SaveFileError("the save file " + path + " has " + std::to_string(contents.size()) +
                            " bytes, but this game needs " + std::to_string(ram.size()));
    }
    ram = contents;
}

void writeSaveFile(const std::string& path, const std::vector<uint8_t>& ram) {
    // Write to a temporary file first and then swap it in. If something goes
    // wrong halfway, the player's old save is still there.
    std::string temporaryPath = path + ".tmp";
    std::error_code error;
    fs::create_directories(fs::path(path).parent_path(), error);

    std::ofstream stream(temporaryPath, std::ios::binary);
    stream.write(reinterpret_cast<const char*>(ram.data()), ram.size());
    stream.close();
    if (!stream) {
        throw SaveFileError("cannot write the save file " + path);
    }

    fs::rename(temporaryPath, path, error);
    if (error) {
        throw SaveFileError("cannot write the save file " + path + ": " + error.message());
    }
}
