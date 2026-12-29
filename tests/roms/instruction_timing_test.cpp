// Measures how many cycles each instruction takes, using the sound chip as a clock.
// It has its own test because it takes much longer than the others.

#include <gtest/gtest.h>

#include "tests/roms/rom_report.h"

TEST(InstructionTimingRom, InstrTiming) {
    expectRomPasses("instr_timing/rom_singles/1-instr_timing.nes");
}

TEST(InstructionTimingRom, BranchTiming) {
    expectRomPasses("instr_timing/rom_singles/2-branch_timing.nes");
}
