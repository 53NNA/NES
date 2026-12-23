#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "src/cartridge/cartridge.h"

// The first 16 bytes of a .nes file (the "iNES" format) describe the rest:
//
//   byte 0-3  "NES" and $1A, which identify the format
//   byte 4    PRG ROM size, in units of 16 KB
//   byte 5    CHR ROM size, in units of 8 KB (0 means CHR RAM)
//   byte 6    MMMM FTBV
//               M: low 4 bits of the mapper number
//               F: four-screen    T: has a trainer
//               B: has a battery  V: 1 = vertical mirroring, 0 = horizontal
//   byte 7    MMMM VVCC
//               M: high 4 bits of the mapper number
//               V: format version (2 means NES 2.0)
//               C: console type (0 means a normal NES)
//   byte 8    PRG RAM size, in units of 8 KB (0 means 8 KB)
//   byte 9-15 not needed here
constexpr size_t kInesHeaderSize = 16;

struct InesHeader {
    size_t prgRomSize = 0;  // all sizes are in bytes
    size_t chrRomSize = 0;
    size_t prgRamSize = 0;
    int mapperId = 0;
    Mirroring mirroring = Mirroring::Horizontal;
    bool hasBattery = false;
    bool hasTrainer = false;
};

// Reads the header at the start of `file`. Throws CartridgeError if this is not
// an iNES file, or if it is a kind we do not support.
InesHeader parseInesHeader(const std::vector<uint8_t>& file);
