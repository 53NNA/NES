// Tests the CPU with ROMs by blargg, which check their own results.

#include <gtest/gtest.h>

#include "tests/roms/rom_report.h"

TEST(InstructionTest, Basics) { expectRomPasses("instr_test-v5/rom_singles/01-basics.nes"); }

TEST(InstructionTest, Implied) { expectRomPasses("instr_test-v5/rom_singles/02-implied.nes"); }

TEST(InstructionTest, Immediate) { expectRomPasses("instr_test-v5/rom_singles/03-immediate.nes"); }

TEST(InstructionTest, ZeroPage) { expectRomPasses("instr_test-v5/rom_singles/04-zero_page.nes"); }

TEST(InstructionTest, ZeroPageXAndY) { expectRomPasses("instr_test-v5/rom_singles/05-zp_xy.nes"); }

TEST(InstructionTest, Absolute) { expectRomPasses("instr_test-v5/rom_singles/06-absolute.nes"); }

TEST(InstructionTest, AbsoluteXAndY) { expectRomPasses("instr_test-v5/rom_singles/07-abs_xy.nes"); }

TEST(InstructionTest, IndirectX) { expectRomPasses("instr_test-v5/rom_singles/08-ind_x.nes"); }

TEST(InstructionTest, IndirectY) { expectRomPasses("instr_test-v5/rom_singles/09-ind_y.nes"); }

TEST(InstructionTest, Branches) { expectRomPasses("instr_test-v5/rom_singles/10-branches.nes"); }

TEST(InstructionTest, Stack) { expectRomPasses("instr_test-v5/rom_singles/11-stack.nes"); }

TEST(InstructionTest, JmpAndJsr) { expectRomPasses("instr_test-v5/rom_singles/12-jmp_jsr.nes"); }

TEST(InstructionTest, Rts) { expectRomPasses("instr_test-v5/rom_singles/13-rts.nes"); }

TEST(InstructionTest, Rti) { expectRomPasses("instr_test-v5/rom_singles/14-rti.nes"); }

TEST(InstructionTest, Brk) { expectRomPasses("instr_test-v5/rom_singles/15-brk.nes"); }

TEST(InstructionTest, Special) { expectRomPasses("instr_test-v5/rom_singles/16-special.nes"); }

TEST(AddressWrapping, AbsoluteX) { expectRomPasses("instr_misc/rom_singles/01-abs_x_wrap.nes"); }

TEST(AddressWrapping, Branches) { expectRomPasses("instr_misc/rom_singles/02-branch_wrap.nes"); }

TEST(ResetButton, KeepsRam) { expectRomPasses("cpu_reset/ram_after_reset.nes"); }

TEST(ResetButton, ChangesOnlySomeRegisters) { expectRomPasses("cpu_reset/registers.nes"); }
