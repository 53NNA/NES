#include "src/cartridge/ines_header.h"

#include <algorithm>

#include "src/cartridge/cartridge_error.h"

namespace {

constexpr size_t kPrgRomUnit = 16 * 1024;
constexpr size_t kChrRomUnit = 8 * 1024;
constexpr size_t kPrgRamUnit = 8 * 1024;
constexpr size_t kChrRamSize = 8 * 1024;

bool startsWithMagicNumber(const std::vector<uint8_t>& file) {
    return file[0] == 'N' && file[1] == 'E' && file[2] == 'S' && file[3] == 0x1A;
}

// The version is in two bits of byte 7.
bool isNes20(const std::vector<uint8_t>& file) { return ((file[7] >> 2) & 0x03) == 2; }

// Some old tools wrote text such as "DiskDude!" over bytes 7-15. In those files
// only bytes 0-6 can be trusted.
bool hasJunkAfterByte6(const std::vector<uint8_t>& file) {
    int version = (file[7] >> 2) & 0x03;
    bool lastBytesAreZero = file[12] == 0 && file[13] == 0 && file[14] == 0 && file[15] == 0;
    return version != 0 || !lastBytesAreZero;
}

void checkConsoleType(const std::vector<uint8_t>& file) {
    if ((file[7] & 0x03) != 0) {
        throw CartridgeError("this game is for an arcade version of the NES");
    }
}

size_t ramSize(int shift) { return shift == 0 ? 0 : size_t{64} << shift; }

// Adds what the bytes after byte 6 say in an NES 2.0 file.
void parseNes20(const std::vector<uint8_t>& file, InesHeader& header) {
    checkConsoleType(file);
    header.mapperId |= (file[7] & 0xF0) | (file[8] & 0x0F) << 8;

    // $F means that the size is written in another way, for strange sizes that no
    // normal game has.
    int prgHighBits = file[9] & 0x0F;
    int chrHighBits = file[9] >> 4;
    if (prgHighBits == 0x0F || chrHighBits == 0x0F) {
        throw CartridgeError("this NES 2.0 file has an unusual ROM size, which is not supported");
    }
    header.prgRomSize += (prgHighBits << 8) * kPrgRomUnit;
    header.chrRomSize += (chrHighBits << 8) * kChrRomUnit;

    // Every cartridge gets at least 8 KB, as in the older format. A game without
    // RAM never uses it.
    size_t prgRam = ramSize(file[10] & 0x0F) + ramSize(file[10] >> 4);
    header.prgRamSize = std::max(prgRam, kPrgRamUnit);

    if (ramSize(file[11] & 0x0F) + ramSize(file[11] >> 4) > kChrRamSize) {
        throw CartridgeError("cartridges with more than 8 KB of CHR RAM are not supported");
    }
}

Mirroring parseMirroring(uint8_t flags) {
    if ((flags & 0x08) != 0) {
        return Mirroring::FourScreen;
    }
    if ((flags & 0x01) != 0) {
        return Mirroring::Vertical;
    }
    return Mirroring::Horizontal;
}

}  // namespace

InesHeader parseInesHeader(const std::vector<uint8_t>& file) {
    if (file.size() < kInesHeaderSize) {
        throw CartridgeError("the file is too small to be a .nes file");
    }
    if (!startsWithMagicNumber(file)) {
        throw CartridgeError("this is not a .nes file: it does not start with \"NES\"");
    }

    InesHeader header;
    header.prgRomSize = file[4] * kPrgRomUnit;
    header.chrRomSize = file[5] * kChrRomUnit;
    header.mapperId = file[6] >> 4;
    header.mirroring = parseMirroring(file[6]);
    header.hasBattery = (file[6] & 0x02) != 0;
    header.hasTrainer = (file[6] & 0x04) != 0;
    header.prgRamSize = kPrgRamUnit;

    if (isNes20(file)) {
        parseNes20(file, header);
    } else if (!hasJunkAfterByte6(file)) {
        checkConsoleType(file);
        header.mapperId |= file[7] & 0xF0;

        // 0 also means 8 KB, because the first version of the format did not
        // have this byte. Newer files use 0 even for games with no RAM.
        if (file[8] != 0) {
            header.prgRamSize = file[8] * kPrgRamUnit;
        }
    }

    if (header.prgRomSize == 0) {
        throw CartridgeError("the file says the cartridge has no program (PRG ROM)");
    }
    return header;
}
