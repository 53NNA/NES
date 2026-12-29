// Tests mappers with ROMs that need them.

#include <gtest/gtest.h>

#include <string>

#include "tests/roms/rom_report.h"
#include "tests/roms/screen_report.h"

namespace {

void expectPassed(const std::string& name) { expectOnScreen(name, "PASSED", "FAILED"); }

}  // namespace

// These combine several test programs into one cartridge, with one program in each
// bank. They only get to the end if switching banks works.
TEST(Mmc1Rom, SoundTestsInBanks) { expectRomPasses("apu_test/apu_test.nes"); }

TEST(Mmc1Rom, VerticalBlankTestsInBanks) { expectRomPasses("ppu_vbl_nmi/ppu_vbl_nmi.nes"); }

TEST(Mmc1Rom, InstructionTestsInBanks) { expectRomPasses("instr_test-v5/official_only.nes"); }

// These check when the MMC3 interrupts.
TEST(Mmc3Rom, Clocking) { expectRomPasses("mmc3_test_2/rom_singles/1-clocking.nes"); }

TEST(Mmc3Rom, Details) { expectRomPasses("mmc3_test_2/rom_singles/2-details.nes"); }

TEST(Mmc3Rom, A12Clocking) { expectRomPasses("mmc3_test_2/rom_singles/3-A12_clocking.nes"); }

TEST(Mmc3Rom, ScanlineTiming) { expectRomPasses("mmc3_test_2/rom_singles/4-scanline_timing.nes"); }

TEST(Mmc3Rom, UsualVersion) { expectRomPasses("mmc3_test_2/rom_singles/5-MMC3.nes"); }

// An older set that covers the same things in a different way.
TEST(Mmc3IrqRom, Clocking) { expectPassed("mmc3_irq_tests/1.Clocking.nes"); }

TEST(Mmc3IrqRom, Details) { expectPassed("mmc3_irq_tests/2.Details.nes"); }

TEST(Mmc3IrqRom, A12Clocking) { expectPassed("mmc3_irq_tests/3.A12_clocking.nes"); }

TEST(Mmc3IrqRom, ScanlineTiming) { expectPassed("mmc3_irq_tests/4.Scanline_timing.nes"); }

TEST(Mmc3IrqRom, RevisionB) { expectPassed("mmc3_irq_tests/6.MMC3_rev_B.nes"); }
