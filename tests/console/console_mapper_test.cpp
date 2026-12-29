// Mappers inside a whole console: programs that switch their own banks, change
// the screen and wait for a line of the picture.

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "src/console/console.h"
#include "tests/mapper/test_cartridge.h"

namespace {

constexpr size_t kBank = 8 * 1024;

void put(Cartridge& cartridge, size_t offset, const std::vector<uint8_t>& bytes) {
    std::copy(bytes.begin(), bytes.end(), cartridge.prgRom.begin() + offset);
}

}  // namespace

// AxROM games keep the same code in every bank, because switching replaces the
// code that is running.
TEST(ConsoleMapper, AxromProgramSwitchesTheBankItRunsIn) {
    Cartridge cartridge = makeCartridge(4, 1);
    cartridge.mapperId = 7;
    for (size_t bank : {0, 1}) {
        size_t start = bank * 4 * kBank;
        put(cartridge, start,
            {
                0xA9,
                0x11,  // LDA #$11      bank 1, second screen
                0x8D,
                0x00,
                0x80,  // STA $8000
                0xAD,
                0x00,
                0x90,  // LDA $9000
                0x4C,
                0x08,
                0x80,  // loop: JMP loop
            });
        put(cartridge, start + 0x1000, {static_cast<uint8_t>(0xB0 + bank)});
        put(cartridge, start + 4 * kBank - 4, {0x00, 0x80});  // reset
    }
    Console console(cartridge);
    for (int i = 0; i < 3; i++) {
        console.step();
    }
    EXPECT_EQ(console.cpu().reg.a, 0xB1);
    console.bus().write(0x2006, 0x24);
    console.bus().write(0x2006, 0x00);
    console.bus().write(0x2007, 0x77);
    EXPECT_EQ(console.ppu().memory().read(0x2000), 0x77);  // All screens are the same.
}

TEST(ConsoleMapper, Mmc3InterruptsAtTheChosenLine) {
    Cartridge cartridge = makeCartridge(2, 1);
    cartridge.mapperId = 4;
    std::fill(cartridge.prgRom.begin(), cartridge.prgRom.end(), 0xEA);  // NOP
    size_t last = 3 * kBank;                                            // $E000
    put(cartridge, last,
        {
            0xA9, 0x40, 0x8D, 0x17, 0x40,  // no interrupts from the sound chip
            0xA9, 0x08, 0x8D, 0x00, 0x20,  // sprites in the second table
            0xA9, 0x18, 0x8D, 0x01, 0x20,  // switch drawing on
            0xA9, 0x32, 0x8D, 0x00, 0xC0,  // 50 lines
            0x8D, 0x01, 0xC0,              // start
            0x8D, 0x01, 0xE0,              // switch the interrupt on
            0x58,                          // CLI
            0x4C, 0x1B, 0xE0,              // loop: JMP loop
        });
    put(cartridge, last + 0x100,
        {
            0x8D,
            0x00,
            0xE0,  // end the interrupt
            0x8D,
            0x01,
            0xE0,  // and get ready for the next one
            0x40,  // RTI
        });
    put(cartridge, cartridge.prgRom.size() - 4, {0x00, 0xE0, 0x00, 0xE1});

    Console console(cartridge);
    std::vector<int> lines;
    while (console.ppu().finishedPictures() < 1) {
        console.step();
        if (console.cpu().reg.pc == 0xE100) {
            lines.push_back(console.ppu().timing().scanline());
        }
    }
    // Line 0 loads the counter, and it reaches 0 at the end of line 50. The CPU
    // answers a moment later, on the next line. Then it takes 51 lines each time.
    EXPECT_EQ(lines, (std::vector<int>{50, 101, 152, 203}));
}
