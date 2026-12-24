#pragma once

#include "src/cartridge/cartridge.h"

// Writing here can select any bank. The last PRG byte is $FF in the cartridges
// below, so a bus conflict there leaves the written value unchanged.
constexpr uint16_t kSafeWriteAddress = 0xFFFF;

// Makes a cartridge filled with a pattern. The pattern's length is a prime
// number, so the same position in two different banks holds different values.
inline Cartridge makeCartridge(int prgBanks, int chrBanks) {
    Cartridge cartridge;
    cartridge.prgRom.resize(prgBanks * 16384);
    for (size_t i = 0; i < cartridge.prgRom.size(); i++) {
        cartridge.prgRom[i] = i % 251;
    }
    if (!cartridge.prgRom.empty()) {
        cartridge.prgRom.back() = 0xFF;
    }
    cartridge.chr.resize(chrBanks * 8192);
    for (size_t i = 0; i < cartridge.chr.size(); i++) {
        cartridge.chr[i] = i % 251;
    }
    cartridge.prgRam.resize(8192);
    return cartridge;
}
