#include "src/mapper/mapper_factory.h"

#include <gtest/gtest.h>

#include "tests/cartridge/expect_error.h"
#include "tests/mapper/test_cartridge.h"

// Selects bank 1 on the kind of mapper that `mapperId` asks for, then checks
// which of the two memories moved. That is what tells the three kinds apart.
void expectBankSwitching(int mapperId, bool prgMoves, bool chrMoves) {
    SCOPED_TRACE(mapperId);
    Cartridge cartridge = makeCartridge(4, 4);
    cartridge.mapperId = mapperId;
    std::unique_ptr<Mapper> mapper = createMapper(cartridge);

    // $8001 holds 1 before switching, so a bus conflict leaves the 1 unchanged.
    mapper->write(0x8001, 1);

    EXPECT_EQ(mapper->read(0x8000), cartridge.prgRom[prgMoves ? 16384 : 0]);
    EXPECT_EQ(mapper->readChr(0x0000), cartridge.chr[chrMoves ? 8192 : 0]);
}

TEST(MapperFactory, CreatesTheRightKind) {
    expectBankSwitching(0, false, false);  // NROM
    expectBankSwitching(2, true, false);   // UxROM
    expectBankSwitching(3, false, true);   // CNROM
}

TEST(MapperFactory, RejectsEveryOtherNumber) {
    for (int mapperId = 0; mapperId < 256; mapperId++) {
        if (mapperId == 0 || mapperId == 2 || mapperId == 3) {
            continue;
        }
        Cartridge cartridge = makeCartridge(1, 1);
        cartridge.mapperId = mapperId;
        expectError([&] { createMapper(cartridge); },
                    "mapper " + std::to_string(mapperId) + " is not supported");
    }
}
