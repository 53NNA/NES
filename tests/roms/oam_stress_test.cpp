// Writes and reads sprite memory in random ways. It has its own test because it
// takes much longer than the others.

#include <gtest/gtest.h>

#include "tests/roms/rom_report.h"

TEST(SpriteMemoryRom, Stress) { expectRomPasses("oam_stress/oam_stress.nes"); }
