#pragma once

#include <gtest/gtest.h>

#include <string>

#include "src/console/console.h"
#include "tests/roms/test_rom_path.h"

// For blargg's newer test ROMs, which check their own results. They report
// through the cartridge's RAM, so we can read the outcome without a picture.
namespace rom_report {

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
constexpr uint64_t kTimeLimit = 40 * kCyclesPerSecond;  // on the NES's own clock

inline void runFor(Console& console, uint64_t cycles) {
    uint64_t end = console.cpuCycles() + cycles;
    while (console.cpuCycles() < end) {
        console.step();
    }
}

inline bool hasReport(Console& console) {
    return console.bus().read(kSignature) == 0xDE && console.bus().read(kSignature + 1) == 0xB0 &&
           console.bus().read(kSignature + 2) == 0x61;
}

inline std::string readMessage(Console& console) {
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

}  // namespace rom_report

// Runs a ROM until it reports a result, and checks that it passed.
inline void expectRomPasses(const std::string& name) {
    using namespace rom_report;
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
