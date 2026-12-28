// Runs nestest, a program that tries almost every CPU instruction, including
// many undocumented ones. It comes with a log of what a correct CPU does, so we
// can compare each step instead of only the final result.

#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <string>

#include "src/console/console.h"
#include "tests/roms/test_rom_path.h"

namespace {

// nestest normally shows a menu on the screen. Starting here instead makes it
// run all its tests by itself.
constexpr uint16_t kAutomaticStart = 0xC000;

// nestest stores the number of its last failed test here, or 0 if there is none.
constexpr uint16_t kOfficialResult = 0x0002;
constexpr uint16_t kUndocumentedResult = 0x0003;

constexpr int kInstructions = 8991;

// Describes the CPU in the same words as the log: "C000 A:00 X:00 ... CYC:7".
std::string describe(Console& console) {
    const Registers& reg = console.cpu().reg;
    char text[80];
    std::snprintf(text, sizeof(text), "%04X A:%02X X:%02X Y:%02X P:%02X SP:%02X CYC:%llu", reg.pc,
                  reg.a, reg.x, reg.y, reg.status, reg.sp,
                  static_cast<unsigned long long>(console.cpuCycles()));
    return text;
}

// Takes the same parts out of a line of the log, which looks like this:
// C000  4C F5 C5  JMP $C5F5      A:00 X:00 Y:00 P:24 SP:FD PPU:  0, 21 CYC:7
std::string expectedState(const std::string& line) {
    size_t registers = line.find("A:");
    size_t ppu = line.find("PPU:");
    size_t cycles = line.find("CYC:");
    if (registers == std::string::npos || ppu == std::string::npos || cycles == std::string::npos) {
        return "a line we do not understand: " + line;
    }
    return line.substr(0, 4) + " " + line.substr(registers, ppu - registers) + line.substr(cycles);
}

}  // namespace

TEST(Nestest, EveryInstructionMatchesTheLog) {
    std::ifstream log(testRomPath("other/nestest.log"));
    ASSERT_TRUE(log) << "cannot open the log";
    Console console(testRomPath("other/nestest.nes"), ::testing::TempDir());
    console.cpu().reg.pc = kAutomaticStart;

    int instructions = 0;
    std::string previousLine = "(start)";
    std::string line;
    while (std::getline(log, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        // The log shows the CPU just before each instruction. If it is wrong,
        // the instruction before it is the one to blame.
        ASSERT_EQ(describe(console), expectedState(line))
            << "after instruction " << instructions << ":\n"
            << previousLine;
        console.step();
        instructions++;
        previousLine = line;
    }

    EXPECT_EQ(instructions, kInstructions);
    EXPECT_EQ(console.bus().read(kOfficialResult), 0);
    EXPECT_EQ(console.bus().read(kUndocumentedResult), 0);
}
