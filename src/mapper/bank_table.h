#pragma once

#include <array>
#include <cstdint>

// Where the cartridge's memory is right now, in small pieces.
//
// Finding a byte takes a mapper several steps, and the console reads more than a
// million bytes per second. But the answer only changes when the program switches
// banks. So the mapper works it out once, and everybody else looks it up here.
struct BankTable {
    std::array<const uint8_t*, 4> prg{};  // $8000-$FFFF in pieces of 8 KB
    std::array<const uint8_t*, 8> chr{};  // $0000-$1FFF of the PPU in pieces of 1 KB

    // Where each of the 4 nametables starts in the PPU's memory.
    std::array<uint16_t, 4> nametables{};

    uint8_t readPrg(uint16_t address) const {
        return prg[(address >> 13) & 0x03][address & 0x1FFF];
    }
    uint8_t readChr(uint16_t address) const { return chr[address >> 10][address & 0x03FF]; }
};
