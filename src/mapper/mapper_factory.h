#pragma once

#include <memory>

#include "src/cartridge/cartridge.h"
#include "src/mapper/mapper.h"

// Creates the kind of mapper that cartridge.mapperId asks for. Throws
// CartridgeError if we do not support it.
std::unique_ptr<Mapper> createMapper(Cartridge cartridge);
