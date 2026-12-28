// Runs test ROMs by blargg, which check their own results. They report through
// the cartridge's RAM, so we can read the outcome without a picture.

#include <gtest/gtest.h>

#include <string>

#include "src/console/console.h"
#include "tests/roms/test_rom_path.h"

namespace {

// How the ROMs report:
//   $6000         a status, see below
//   $6001-$6003   DE B0 61 once the status can be trusted
//   $6004 onward  a message, ending with a zero byte
constexpr uint16_t kStatus = 0x6000;
constexpr uint16_t kSignature = 0x6001;
constexpr uint16_t kMessage = 0x6004;
constexpr uint16_t kEndOfRam = 0x7FFF;

constexpr uint8_t kPassed = 0x00;
constexpr uint8_t kRunning = 0x80;
constexpr uint8_t kPressReset = 0x81;  // at least 100 ms from now

constexpr uint64_t kCyclesPerSecond = 1789773;
constexpr uint64_t kTimeLimit = 20 * kCyclesPerSecond;  // on the NES's own clock

void runFor(Console& console, uint64_t cycles) {
    uint64_t end = console.cpuCycles() + cycles;
    while (console.cpuCycles() < end) {
        console.step();
    }
}

bool hasReport(Console& console) {
    return console.bus().read(kSignature) == 0xDE && console.bus().read(kSignature + 1) == 0xB0 &&
           console.bus().read(kSignature + 2) == 0x61;
}

std::string readMessage(Console& console) {
    std::string message;
    for (uint16_t address = kMessage; address <= kEndOfRam; address++) {
        char letter = static_cast<char>(console.bus().read(address));
        if (letter == '\0') {
            break;
        }
        message += letter;
    }
    return message;
}

// Runs a ROM until it reports a result, and checks that it passed.
void expectRomPasses(const std::string& name) {
    Console console(testRomPath(name), ::testing::TempDir());

    int status = kRunning;
    while (status == kRunning && console.cpuCycles() < kTimeLimit) {
        // Our own reads use the bus too, so only look now and then.
        runFor(console, 10000);
        if (!hasReport(console)) {
            continue;
        }
        status = console.bus().read(kStatus);
        if (status == kPressReset) {
            runFor(console, kCyclesPerSecond / 5);
            console.reset();
            // Clear the request, or we would see it again right away.
            console.bus().write(kStatus, kRunning);
            status = kRunning;
        }
    }

    ASSERT_TRUE(hasReport(console)) << name << " never reported anything";
    ASSERT_NE(status, kRunning) << name << " did not finish in time";
    EXPECT_EQ(status, kPassed) << name << " says:\n" << readMessage(console);
}

}  // namespace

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
