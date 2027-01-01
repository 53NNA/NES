#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "src/console/console.h"

// Turns any amount of data into one number (FNV-1a). If a single bit of the data
// changes, so does the number.
class Hash {
  public:
    void add(const void* data, size_t size);
    void addNumber(uint64_t number);
    uint64_t value() const;

  private:
    uint64_t value_ = 0xcbf29ce484222325;
};

// One number for each part of a console, so that a difference between two versions
// of the emulator also tells us where to look.
struct StateHashes {
    uint64_t picture = 0;
    uint64_t sound = 0;   // how many samples, and every bit of them
    uint64_t cpu = 0;     // registers and the number of cycles so far
    uint64_t memory = 0;  // RAM and save RAM
    uint64_t ppu = 0;     // its memory, sprites and position in the picture
};

StateHashes hashState(Console& console, const std::vector<float>& samples);
