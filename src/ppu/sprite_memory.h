#pragma once

#include <array>
#include <cstdint>

// The PPU's list of 64 sprites, 4 bytes each. Also known as OAM ("object
// attribute memory"). Each sprite has:
//
//   byte 0  Y: the line above its top line
//   byte 1  tile number
//   byte 2  attributes: flips, priority and palette. Bits 2-4 do not exist.
//   byte 3  X: its left column
class SpriteMemory {
  public:
    void setAddress(uint8_t address);  // $2003

    // $2004. Writing moves on to the next byte; reading does not.
    uint8_t read() const;
    void write(uint8_t value);

    uint8_t at(uint8_t address) const { return bytes_[address]; }

    // Goes up with every write, so that others know when to look again.
    uint32_t version() const { return version_; }

  private:
    std::array<uint8_t, 256> bytes_{};
    uint8_t address_ = 0;
    uint32_t version_ = 1;
};
