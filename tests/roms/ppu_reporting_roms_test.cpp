// Tests the PPU with ROMs that report their results through the cartridge's RAM.

#include <gtest/gtest.h>

#include "tests/roms/rom_report.h"

TEST(VerticalBlankRom, VblBasics) { expectRomPasses("ppu_vbl_nmi/rom_singles/01-vbl_basics.nes"); }

TEST(VerticalBlankRom, VblSetTime) {
    expectRomPasses("ppu_vbl_nmi/rom_singles/02-vbl_set_time.nes");
}

TEST(VerticalBlankRom, VblClearTime) {
    expectRomPasses("ppu_vbl_nmi/rom_singles/03-vbl_clear_time.nes");
}

TEST(VerticalBlankRom, NmiControl) {
    expectRomPasses("ppu_vbl_nmi/rom_singles/04-nmi_control.nes");
}

TEST(VerticalBlankRom, NmiTiming) { expectRomPasses("ppu_vbl_nmi/rom_singles/05-nmi_timing.nes"); }

TEST(VerticalBlankRom, Suppression) {
    expectRomPasses("ppu_vbl_nmi/rom_singles/06-suppression.nes");
}

TEST(VerticalBlankRom, NmiOnTiming) {
    expectRomPasses("ppu_vbl_nmi/rom_singles/07-nmi_on_timing.nes");
}

TEST(VerticalBlankRom, NmiOffTiming) {
    expectRomPasses("ppu_vbl_nmi/rom_singles/08-nmi_off_timing.nes");
}

TEST(VerticalBlankRom, EvenOddFrames) {
    expectRomPasses("ppu_vbl_nmi/rom_singles/09-even_odd_frames.nes");
}

TEST(VerticalBlankRom, EvenOddTiming) {
    expectRomPasses("ppu_vbl_nmi/rom_singles/10-even_odd_timing.nes");
}

TEST(SpriteMemoryRom, Read) { expectRomPasses("oam_read/oam_read.nes"); }

TEST(PpuRegistersRom, OpenBus) { expectRomPasses("ppu_open_bus/ppu_open_bus.nes"); }
