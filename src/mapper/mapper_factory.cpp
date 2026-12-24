#include "src/mapper/mapper_factory.h"

#include <string>
#include <utility>

#include "src/cartridge/cartridge_error.h"
#include "src/mapper/cnrom.h"
#include "src/mapper/nrom.h"
#include "src/mapper/uxrom.h"

std::unique_ptr<Mapper> createMapper(Cartridge cartridge) {
    switch (cartridge.mapperId) {
        case 0:
            return std::make_unique<Nrom>(std::move(cartridge));
        case 2:
            return std::make_unique<Uxrom>(std::move(cartridge));
        case 3:
            return std::make_unique<Cnrom>(std::move(cartridge));
        default:
            throw CartridgeError("mapper " + std::to_string(cartridge.mapperId) +
                                 " is not supported yet");
    }
}
