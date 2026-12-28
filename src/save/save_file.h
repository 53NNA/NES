#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

// Save files hold the memory that a cartridge's battery would keep alive. They
// are a plain copy of that memory, like the .sav files of other emulators.

// Thrown when a save file cannot be read or written. what() says why.
class SaveFileError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};

// Where a game's progress is kept: the ROM's name inside `saveFolder`.
// For example, "roms/zelda.nes" and "saves" give "saves/zelda.sav".
std::string savePathFor(const std::string& romPath, const std::string& saveFolder);

// Fills `ram` from a save file. If there is no file yet, `ram` stays as it is:
// that is just a game nobody has saved before. Throws SaveFileError if the file
// is not the same size as `ram`, because then it belongs to something else.
void readSaveFile(const std::string& path, std::vector<uint8_t>& ram);

// Creates the folder if needed and replaces any older save.
void writeSaveFile(const std::string& path, const std::vector<uint8_t>& ram);
