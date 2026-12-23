#include "src/cartridge/ines_loader.h"

#include <algorithm>
#include <fstream>
#include <iterator>

#include "src/cartridge/cartridge_error.h"
#include "src/cartridge/ines_header.h"

namespace {

constexpr size_t kChrRamSize = 8 * 1024;

// A trainer is 512 bytes of extra code that some old copying devices added. It
// belongs at CPU address $7000, and PRG RAM starts at $6000.
constexpr size_t kTrainerSize = 512;
constexpr size_t kTrainerOffsetInPrgRam = 0x1000;

}  // namespace

Cartridge parseInes(const std::vector<uint8_t>& file) {
    InesHeader header = parseInesHeader(file);

    // The parts follow each other: header, trainer (if any), PRG ROM, CHR ROM.
    size_t trainerStart = kInesHeaderSize;
    size_t prgStart = trainerStart + (header.hasTrainer ? kTrainerSize : 0);
    size_t chrStart = prgStart + header.prgRomSize;
    size_t end = chrStart + header.chrRomSize;

    // Extra bytes at the end are fine: some files have the game's title there.
    if (file.size() < end) {
        throw CartridgeError("the file is incomplete: expected " + std::to_string(end) +
                             " bytes but it has " + std::to_string(file.size()));
    }

    Cartridge cartridge;
    cartridge.mapperId = header.mapperId;
    cartridge.mirroring = header.mirroring;
    cartridge.hasBattery = header.hasBattery;

    cartridge.prgRom.assign(file.begin() + prgStart, file.begin() + chrStart);

    cartridge.chrIsRam = header.chrRomSize == 0;
    if (cartridge.chrIsRam) {
        cartridge.chr.assign(kChrRamSize, 0);
    } else {
        cartridge.chr.assign(file.begin() + chrStart, file.begin() + end);
    }

    cartridge.prgRam.assign(header.prgRamSize, 0);
    if (header.hasTrainer) {
        std::copy(file.begin() + trainerStart, file.begin() + prgStart,
                  cartridge.prgRam.begin() + kTrainerOffsetInPrgRam);
    }
    return cartridge;
}

Cartridge loadInesFile(const std::string& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        throw CartridgeError("cannot open " + path);
    }
    std::vector<uint8_t> file{std::istreambuf_iterator<char>(stream),
                              std::istreambuf_iterator<char>()};
    return parseInes(file);
}
