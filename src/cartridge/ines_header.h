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
//
// NES 2.0 is a newer version of the format. Bytes 0-7 are the same, but the ones
// after that say more:
//
//   byte 8    SSSS MMMM   M: bits 8-11 of the mapper number
//                         S: variant of the mapper (we do not need it)
//   byte 9    CCCC PPPP   P: bits 8-11 of the PRG ROM size, C: of the CHR ROM size
//   byte 10   BBBB RRRR   R: PRG RAM size, B: size of PRG RAM with a battery
//   byte 11   BBBB RRRR   the same for CHR RAM
//                         These sizes are 64 << n bytes, and 0 means none.
//   byte 12-15 not needed here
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
// an iNES or NES 2.0 file, or if it is a kind we do not support.
InesHeader parseInesHeader(const std::vector<uint8_t>& file);
