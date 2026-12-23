#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "src/cartridge/cartridge.h"

// Both functions throw CartridgeError if the cartridge cannot be loaded.

// Builds a cartridge from the contents of a .nes file.
Cartridge parseInes(const std::vector<uint8_t>& file);

// Reads a .nes file from disk and parses it.
Cartridge loadInesFile(const std::string& path);
