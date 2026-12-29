#include "src/mapper/mmc3.h"

#include <gtest/gtest.h>

#include <vector>

#include "tests/mapper/test_cartridge.h"

namespace {

void setBank(Mapper& mapper, int number, int bank, int arrangement = 0) {
    mapper.write(0x8000, arrangement | number);
    mapper.write(0x8001, bank);
}

// Checks that 8 KB at `address` show this bank of the program.
void expectPrgBank(Mapper& mapper, const Cartridge& cartridge, uint16_t address, int bank) {
    for (int offset = 0; offset < 8192; offset += 3) {
        ASSERT_EQ(mapper.read(address + offset), cartridge.prgRom[bank * 8192 + offset])
            << "address " << address + offset << " bank " << bank;
    }
}

// Checks which bank of 1 KB each of the 8 parts of the tiles shows.
void expectChrBanks(Mapper& mapper, const Cartridge& cartridge, const std::vector<int>& banks) {
    for (int address = 0; address < 0x2000; address++) {
        ASSERT_EQ(mapper.readChr(address),
                  cartridge.chr[banks[address / 1024] * 1024 + address % 1024])
            << "address " << address;
    }
}

// What the mapper sees of one line of the picture: A12 is 0 for `cyclesLow` CPU
// cycles and then becomes 1.
void drawLine(Mapper& mapper, int cyclesLow = 80) {
    mapper.ppuAddressChanged(0x0000);
    for (int i = 0; i < cyclesLow; i++) {
        mapper.cpuCyclePassed();
    }
    mapper.ppuAddressChanged(0x1000);
}

// After how many lines does it interrupt? Gives up after 1000.
int linesUntilIrq(Mapper& mapper) {
    for (int line = 1; line <= 1000; line++) {
        drawLine(mapper);
        if (mapper.irqRequested()) {
            return line;
        }
    }
    return -1;
}

void startCounting(Mapper& mapper, int lines) {
    mapper.write(0xC000, lines);
    mapper.write(0xC001, 0);
    mapper.write(0xE000, 0);
    mapper.write(0xE001, 0);
}

}  // namespace

TEST(Mmc3, SwitchesTwoPartsOfTheProgram) {
    Cartridge cartridge = makeCartridge(32, 1);  // 64 banks of 8 KB
    Mmc3 mapper(cartridge);
    for (int bank = 0; bank < 64; bank++) {
        setBank(mapper, 6, bank);
        setBank(mapper, 7, 63 - bank);
        expectPrgBank(mapper, cartridge, 0x8000, bank);
        expectPrgBank(mapper, cartridge, 0xA000, 63 - bank);
        expectPrgBank(mapper, cartridge, 0xC000, 62);
        expectPrgBank(mapper, cartridge, 0xE000, 63);
    }
}

TEST(Mmc3, ProgramPartsCanTradePlaces) {
    Cartridge cartridge = makeCartridge(4, 1);  // 8 banks of 8 KB
    Mmc3 mapper(cartridge);
    setBank(mapper, 6, 2, 0x40);
    setBank(mapper, 7, 3, 0x40);
    expectPrgBank(mapper, cartridge, 0x8000, 6);
    expectPrgBank(mapper, cartridge, 0xA000, 3);
    expectPrgBank(mapper, cartridge, 0xC000, 2);
    expectPrgBank(mapper, cartridge, 0xE000, 7);
}

TEST(Mmc3, StartsWithTheLastBankInPlace) {
    Cartridge cartridge = makeCartridge(16, 1);
    Mmc3 mapper(cartridge);
    expectPrgBank(mapper, cartridge, 0xE000, 31);
}

TEST(Mmc3, SwitchesTiles) {
    Cartridge cartridge = makeCartridge(2, 32);  // 256 banks of 1 KB
    Mmc3 mapper(cartridge);
    for (int arrangement : {0x00, 0x80}) {
        setBank(mapper, 0, 100, arrangement);
        setBank(mapper, 1, 203, arrangement);  // 2 KB banks ignore the lowest bit
        setBank(mapper, 2, 7, arrangement);
        setBank(mapper, 3, 255, arrangement);
        setBank(mapper, 4, 0, arrangement);
        setBank(mapper, 5, 64, arrangement);
        if (arrangement == 0) {
            expectChrBanks(mapper, cartridge, {100, 101, 202, 203, 7, 255, 0, 64});
        } else {
            expectChrBanks(mapper, cartridge, {7, 255, 0, 64, 100, 101, 202, 203});
        }
    }
}

TEST(Mmc3, RegistersRepeatAtEvenAndOddAddresses) {
    Cartridge cartridge = makeCartridge(8, 1);
    Mmc3 mapper(cartridge);
    mapper.write(0x9FFE, 6);
    mapper.write(0x9FFF, 5);
    expectPrgBank(mapper, cartridge, 0x8000, 5);
}

TEST(Mmc3, Mirroring) {
    Mmc3 mapper(makeCartridge(2, 1));
    mapper.write(0xA000, 1);
    EXPECT_EQ(mapper.mirroring(), Mirroring::Horizontal);
    mapper.write(0xA000, 0);
    EXPECT_EQ(mapper.mirroring(), Mirroring::Vertical);
    mapper.write(0xA001, 1);  // This register is for something else.
    EXPECT_EQ(mapper.mirroring(), Mirroring::Vertical);

    Cartridge cartridge = makeCartridge(2, 1);
    cartridge.mirroring = Mirroring::FourScreen;
    Mmc3 fourScreen(cartridge);
    fourScreen.write(0xA000, 1);
    EXPECT_EQ(fourScreen.mirroring(), Mirroring::FourScreen);
}

TEST(Mmc3, InterruptsAfterTheChosenNumberOfLines) {
    for (int lines : {1, 2, 100, 255}) {
        Mmc3 mapper(makeCartridge(2, 1));
        startCounting(mapper, lines);
        // The first line only loads the counter.
        EXPECT_EQ(linesUntilIrq(mapper), lines + 1);

        // It goes on by itself, once the program has seen the interrupt.
        mapper.write(0xE000, 0);
        EXPECT_FALSE(mapper.irqRequested());
        mapper.write(0xE001, 0);
        EXPECT_EQ(linesUntilIrq(mapper), lines + 1);
    }
}

TEST(Mmc3, CountingZeroLinesInterruptsOnEveryLine) {
    Mmc3 mapper(makeCartridge(2, 1));
    startCounting(mapper, 0);
    for (int i = 0; i < 5; i++) {
        EXPECT_EQ(linesUntilIrq(mapper), 1);
        mapper.write(0xE000, 0);
        mapper.write(0xE001, 0);
    }
}

TEST(Mmc3, CountsWithoutInterruptingWhileSwitchedOff) {
    Mmc3 mapper(makeCartridge(2, 1));
    startCounting(mapper, 10);
    mapper.write(0xE000, 0);
    for (int i = 0; i < 5; i++) {
        drawLine(mapper);
    }
    mapper.write(0xE001, 0);
    EXPECT_EQ(linesUntilIrq(mapper), 11 - 5);
}

TEST(Mmc3, NeverInterruptsWhileSwitchedOff) {
    Mmc3 mapper(makeCartridge(2, 1));
    startCounting(mapper, 1);
    mapper.write(0xE000, 0);
    EXPECT_EQ(linesUntilIrq(mapper), -1);
}

TEST(Mmc3, CanStartOverInTheMiddle) {
    Mmc3 mapper(makeCartridge(2, 1));
    startCounting(mapper, 10);
    for (int i = 0; i < 8; i++) {
        drawLine(mapper);
    }
    mapper.write(0xC000, 3);  // Alone, this only matters the next time.
    mapper.write(0xC001, 0);
    EXPECT_EQ(linesUntilIrq(mapper), 4);
}

TEST(Mmc3, IgnoresShortDropsBetweenTiles) {
    Mmc3 mapper(makeCartridge(2, 1));
    startCounting(mapper, 0);
    drawLine(mapper);
    mapper.write(0xE000, 0);
    mapper.write(0xE001, 0);
    for (int i = 0; i < 100; i++) {
        drawLine(mapper, 2);
        ASSERT_FALSE(mapper.irqRequested());
    }
    drawLine(mapper, 3);
    EXPECT_TRUE(mapper.irqRequested());
}
