// Tests the PPU with older ROMs, which only write their results on the screen.

#include <gtest/gtest.h>

#include <string>

#include "tests/roms/screen_report.h"

namespace {

void expectPassed(const std::string& name) { expectOnScreen(name, "PASSED", "FAILED"); }

}  // namespace

TEST(PpuMemoryRom, PaletteRam) { expectResult1("blargg_ppu_tests_2005.09.15b/palette_ram.nes"); }

TEST(PpuMemoryRom, SpriteRam) { expectResult1("blargg_ppu_tests_2005.09.15b/sprite_ram.nes"); }

TEST(PpuMemoryRom, VblClearTime) {
    expectResult1("blargg_ppu_tests_2005.09.15b/vbl_clear_time.nes");
}

TEST(PpuMemoryRom, VramAccess) { expectResult1("blargg_ppu_tests_2005.09.15b/vram_access.nes"); }

TEST(SpriteZeroHitRom, Basics) { expectPassed("sprite_hit_tests_2005.10.05/01.basics.nes"); }

TEST(SpriteZeroHitRom, Alignment) { expectPassed("sprite_hit_tests_2005.10.05/02.alignment.nes"); }

TEST(SpriteZeroHitRom, Corners) { expectPassed("sprite_hit_tests_2005.10.05/03.corners.nes"); }

TEST(SpriteZeroHitRom, Flip) { expectPassed("sprite_hit_tests_2005.10.05/04.flip.nes"); }

TEST(SpriteZeroHitRom, LeftClip) { expectPassed("sprite_hit_tests_2005.10.05/05.left_clip.nes"); }

TEST(SpriteZeroHitRom, RightEdge) { expectPassed("sprite_hit_tests_2005.10.05/06.right_edge.nes"); }

TEST(SpriteZeroHitRom, ScreenBottom) {
    expectPassed("sprite_hit_tests_2005.10.05/07.screen_bottom.nes");
}

TEST(SpriteZeroHitRom, DoubleHeight) {
    expectPassed("sprite_hit_tests_2005.10.05/08.double_height.nes");
}

TEST(SpriteZeroHitRom, TimingBasics) {
    expectPassed("sprite_hit_tests_2005.10.05/09.timing_basics.nes");
}

TEST(SpriteZeroHitRom, TimingOrder) {
    expectPassed("sprite_hit_tests_2005.10.05/10.timing_order.nes");
}

TEST(SpriteZeroHitRom, EdgeTiming) {
    expectPassed("sprite_hit_tests_2005.10.05/11.edge_timing.nes");
}

TEST(SpriteOverflowRom, Basics) { expectPassed("sprite_overflow_tests/1.Basics.nes"); }

TEST(SpriteOverflowRom, Details) { expectPassed("sprite_overflow_tests/2.Details.nes"); }

TEST(SpriteOverflowRom, Emulator) { expectPassed("sprite_overflow_tests/5.Emulator.nes"); }
