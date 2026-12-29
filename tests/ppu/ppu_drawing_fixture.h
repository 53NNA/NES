#pragma once

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "src/mapper/nrom.h"
#include "src/ppu/ppu.h"
#include "tests/mapper/test_cartridge.h"

// A PPU with writable tiles, for tests that look at the picture. Everything is
// set up through the registers, just as a program would do it.
class PpuDrawingTest : public ::testing::Test {
  protected:
    static Cartridge makeRamCartridge() {
        Cartridge cartridge = makeCartridge(1, 1);
        cartridge.chrIsRam = true;
        cartridge.chr.assign(cartridge.chr.size(), 0);
        cartridge.mirroring = Mirroring::Vertical;
        return cartridge;
    }

    void SetUp() override {
        // Color i is just the number i, so a pixel shows which entry it used.
        for (int i = 0; i < 32; i++) {
            poke(0x3F00 + i, i);
        }
        poke(0x3F00, kBackdrop);
        for (int i = 0; i < 64; i++) {
            setSprite(i, 0, 256, 0, 0);  // below the picture
        }
    }

    void poke(uint16_t address, uint8_t value) {
        ppu.read(0x2002);
        ppu.write(0x2006, address >> 8);
        ppu.write(0x2006, address & 0xFF);
        ppu.write(0x2007, value);
    }

    // `x` and `y` are where its top left pixel appears.
    void setSprite(int number, int x, int y, int tile, int attributes) {
        ppu.write(0x2003, number * 4);
        ppu.write(0x2004, y - 1);
        ppu.write(0x2004, tile);
        ppu.write(0x2004, attributes);
        ppu.write(0x2004, x);
    }

    // Fills a tile with one color, 0-3. `tile` 256 and up is the second table.
    void makeSolidTile(int tile, int color) {
        for (int row = 0; row < 8; row++) {
            setTileRow(tile, row, (color & 1) != 0 ? 0xFF : 0, (color & 2) != 0 ? 0xFF : 0);
        }
    }

    void setTileRow(int tile, int row, uint8_t low, uint8_t high) {
        poke(tile * 16 + row, low);
        poke(tile * 16 + row + 8, high);
    }

    // Sets the scroll position and draws two pictures. The first may have started
    // before everything was ready.
    void draw(uint8_t control, uint8_t mask, int scrollX = 0, int scrollY = 0) {
        ppu.read(0x2002);
        ppu.write(0x2000, control);
        ppu.write(0x2005, scrollX);
        ppu.write(0x2005, scrollY);
        ppu.write(0x2001, mask);
        runPicture();
        runPicture();
    }

    void runTo(int scanline, int dot) {
        do {
            ppu.tick();
        } while (!ppu.timing().isAt(scanline, dot));
    }

    void runPicture() {
        uint64_t finished = ppu.finishedPictures();
        while (ppu.finishedPictures() == finished) {
            ppu.tick();
        }
    }

    int pixel(int x, int y) const { return ppu.frame().at(x, y); }

    static constexpr uint8_t kBackdrop = 0x3F;

    // Values for $2001
    static constexpr uint8_t kBackgroundOn = 0x0A;
    static constexpr uint8_t kSpritesOn = 0x14;

    Nrom mapper{makeRamCartridge()};
    Ppu ppu{mapper};
};
