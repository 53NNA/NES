// Tests the sound chip with ROMs by blargg. They measure to the exact CPU cycle
// when the APU does things.

#include <gtest/gtest.h>

#include "tests/roms/rom_report.h"
#include "tests/roms/screen_report.h"

TEST(ApuRom, LenCtr) { expectRomPasses("apu_test/rom_singles/1-len_ctr.nes"); }

TEST(ApuRom, LenTable) { expectRomPasses("apu_test/rom_singles/2-len_table.nes"); }

TEST(ApuRom, IrqFlag) { expectRomPasses("apu_test/rom_singles/3-irq_flag.nes"); }

TEST(ApuRom, Jitter) { expectRomPasses("apu_test/rom_singles/4-jitter.nes"); }

TEST(ApuRom, LenTiming) { expectRomPasses("apu_test/rom_singles/5-len_timing.nes"); }

TEST(ApuRom, IrqFlagTiming) { expectRomPasses("apu_test/rom_singles/6-irq_flag_timing.nes"); }

TEST(ApuRom, DmcBasics) { expectRomPasses("apu_test/rom_singles/7-dmc_basics.nes"); }

TEST(ApuRom, DmcRates) { expectRomPasses("apu_test/rom_singles/8-dmc_rates.nes"); }

TEST(ApuResetRom, Register4015Cleared) { expectRomPasses("apu_reset/4015_cleared.nes"); }

TEST(ApuResetRom, Register4017Timing) { expectRomPasses("apu_reset/4017_timing.nes"); }

TEST(ApuResetRom, Register4017Written) { expectRomPasses("apu_reset/4017_written.nes"); }

TEST(ApuResetRom, IrqFlagCleared) { expectRomPasses("apu_reset/irq_flag_cleared.nes"); }

TEST(ApuResetRom, LenCtrsEnabled) { expectRomPasses("apu_reset/len_ctrs_enabled.nes"); }

TEST(ApuResetRom, WorksImmediately) { expectRomPasses("apu_reset/works_immediately.nes"); }

// An older set that covers some of the same things in more detail.
TEST(ApuTimingRom, LenCtr) { expectResult1("blargg_apu_2005.07.30/01.len_ctr.nes"); }

TEST(ApuTimingRom, LenTable) { expectResult1("blargg_apu_2005.07.30/02.len_table.nes"); }

TEST(ApuTimingRom, IrqFlag) { expectResult1("blargg_apu_2005.07.30/03.irq_flag.nes"); }

TEST(ApuTimingRom, ClockJitter) { expectResult1("blargg_apu_2005.07.30/04.clock_jitter.nes"); }

TEST(ApuTimingRom, LenTimingMode0) {
    expectResult1("blargg_apu_2005.07.30/05.len_timing_mode0.nes");
}

TEST(ApuTimingRom, LenTimingMode1) {
    expectResult1("blargg_apu_2005.07.30/06.len_timing_mode1.nes");
}

TEST(ApuTimingRom, IrqFlagTiming) { expectResult1("blargg_apu_2005.07.30/07.irq_flag_timing.nes"); }

TEST(ApuTimingRom, IrqTiming) { expectResult1("blargg_apu_2005.07.30/08.irq_timing.nes"); }

TEST(ApuTimingRom, ResetTiming) { expectResult1("blargg_apu_2005.07.30/09.reset_timing.nes"); }

TEST(ApuTimingRom, LenHaltTiming) { expectResult1("blargg_apu_2005.07.30/10.len_halt_timing.nes"); }

TEST(ApuTimingRom, LenReloadTiming) {
    expectResult1("blargg_apu_2005.07.30/11.len_reload_timing.nes");
}

TEST(DmcRom, ReadingASampleDoesNotDisturbWritesToThePpu) {
    expectOnScreen("dmc_dma_during_read4/dma_2007_write.nes", "Passed", "Failed");
}
