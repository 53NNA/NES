#include "src/mapper/mapper_factory.h"

#include <string>
#include <utility>

#include "src/cartridge/cartridge_error.h"
#include "src/mapper/axrom.h"
#include "src/mapper/cnrom.h"
#include "src/mapper/mmc1.h"
#include "src/mapper/mmc3.h"
#include "src/mapper/nrom.h"
#include "src/mapper/uxrom.h"

std::unique_ptr<Mapper> createMapper(Cartridge cartridge) {
    switch (cartridge.mapperId) {
        case 0:
            return std::make_unique<Nrom>(std::move(cartridge));
        case 1:
            return std::make_unique<Mmc1>(std::move(cartridge));
        case 2:
            return std::make_unique<Uxrom>(std::move(cartridge));
        case 3:
            return std::make_unique<Cnrom>(std::move(cartridge));
        case 4:
            return std::make_unique<Mmc3>(std::move(cartridge));
        case 7:
            return std::make_unique<Axrom>(std::move(cartridge));
        default:
            throw CartridgeError("mapper " + std::to_string(cartridge.mapperId) +
                                 " is not supported yet");
    }
}
