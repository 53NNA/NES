// The sound chip inside a whole console: its interrupts, and the bytes that the
// DMC reads while the CPU waits.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "src/console/console.h"
#include "tests/mapper/test_cartridge.h"

namespace {

constexpr uint16_t kProgram = 0x8000;
constexpr uint16_t kIrqHandler = 0xA000;
constexpr uint16_t kRecording = 0xC000;

// A cartridge with a program, and a recording of 0xFF bytes at $C000.
Cartridge cartridgeWith(const std::vector<uint8_t>& program) {
    Cartridge cartridge = makeCartridge(2, 1);
    std::fill(cartridge.prgRom.begin(), cartridge.prgRom.end(), 0xEA);  // NOP
    std::copy(program.begin(), program.end(), cartridge.prgRom.begin());
    std::fill_n(cartridge.prgRom.begin() + (kRecording - 0x8000), 0x1000, 0xFF);
    const uint8_t kVectors[] = {
        0x00,
        0x90,  // NMI
        kProgram & 0xFF,
        kProgram >> 8,  // reset
        kIrqHandler & 0xFF,
        kIrqHandler >> 8,  // IRQ
    };
    std::copy(std::begin(kVectors), std::end(kVectors), cartridge.prgRom.end() - 6);
    return cartridge;
}

uint64_t cyclesUntil(Console& console, uint16_t pc) {
    while (console.cpu().reg.pc != pc && console.cpuCycles() < 200000) {
        console.step();
    }
    return console.cpuCycles();
}

}  // namespace

TEST(ConsoleSound, FrameCounterInterruptsTheProgram) {
    Console console(cartridgeWith({
        0x58,  // CLI
        0x4C,
        0x01,
        0x80,  // loop: JMP loop
    }));
    // 29828 cycles after the reset, plus the 7 to start the handler. The JMP that
    // was running has to finish first.
    uint64_t cycles = cyclesUntil(console, kIrqHandler);
    EXPECT_GE(cycles, 29828u + 7);
    EXPECT_LE(cycles, 29828u + 7 + 6);
}

TEST(ConsoleSound, ReadingTheStatusEndsTheInterrupt) {
    Cartridge cartridge = cartridgeWith({
        0x58,  // CLI
        0x4C,
        0x01,
        0x80,  // loop: JMP loop
    });
    const uint8_t kHandler[] = {
        0xE8,              // INX
        0xAD, 0x15, 0x40,  // LDA $4015
        0x40,              // RTI
    };
    std::copy(std::begin(kHandler), std::end(kHandler),
              cartridge.prgRom.begin() + (kIrqHandler - 0x8000));
    Console console(cartridge);
    int before = console.cpu().reg.x;
    while (console.cpuCycles() < 29830 * 5 + 1000) {
        console.step();
    }
    EXPECT_EQ(console.cpu().reg.x - before, 5);
}

TEST(ConsoleSound, DmcReadsTheCartridgeAndInterrupts) {
    Console console(cartridgeWith({
        0xA9, 0x40, 0x8D, 0x17, 0x40,  // no frame counter interrupts
        0xA9, 0x8F, 0x8D, 0x10, 0x40,  // DMC: interrupt at the end, fastest
        0xA9, 0x00, 0x8D, 0x12, 0x40,  // from $C000
        0xA9, 0x01, 0x8D, 0x13, 0x40,  // 17 bytes
        0xA9, 0x10, 0x8D, 0x15, 0x40,  // go
        0x58,                          // CLI
        0x4C, 0x1A, 0x80,              // loop: JMP loop
    }));
    uint64_t cycles = cyclesUntil(console, kIrqHandler);
    // The first byte is read at once and the others every 8 bits of 54 cycles.
    EXPECT_GT(cycles, 15u * 8 * 54);
    EXPECT_LT(cycles, 17u * 8 * 54 + 100);
    // Every bit was 1, so the level went up by 2 each time.
    EXPECT_GE(console.apu().dmc().output(), 120);
}

TEST(ConsoleSound, DmcTakesTimeFromTheCpu) {
    // The same program, with and without a recording that plays in a loop.
    uint64_t steps[2] = {0, 0};
    for (int playing : {0, 1}) {
        Console console(cartridgeWith({
            0xA9,
            0x4F,
            0x8D,
            0x10,
            0x40,  // DMC: loop, fastest
            0xA9,
            static_cast<uint8_t>(playing * 0x10),
            0x8D,
            0x15,
            0x40,
            0x4C,
            0x0A,
            0x80,  // loop: JMP loop
        }));
        while (console.cpuCycles() < 100000) {
            console.step();
            steps[playing]++;
        }
    }
    // It reads 100000 / (8 * 54) = 231 bytes, and each one takes 3 or 4 cycles.
    // A JMP takes 3.
    double lostCycles = (steps[0] - steps[1]) * 3.0;
    EXPECT_GE(lostCycles, 231 * 3 - 10);
    EXPECT_LE(lostCycles, 231 * 4 + 10);
}

TEST(ConsoleSound, DmcWaitsAreExtraDuringSpriteDma) {
    Console console(cartridgeWith({
        0xA9,
        0x4F,
        0x8D,
        0x10,
        0x40,  // DMC: loop, fastest
        0xA9,
        0x10,
        0x8D,
        0x15,
        0x40,
        0xA9,
        0x02,
        0x8D,
        0x14,
        0x40,  // copy the sprites
    }));
    for (int i = 0; i < 5; i++) {
        console.step();
    }
    int cycles = console.step();  // 4 for STA, 513 or 514 to copy, and the DMC
    EXPECT_GT(cycles, 4 + 514);
    EXPECT_LE(cycles, 4 + 514 + 2 * 4);
}

TEST(ConsoleSound, OnePictureHasTheRightAmountOfSound) {
    Console console(cartridgeWith({
        0xA9, 0x01, 0x8D, 0x15, 0x40,  // pulse 1
        0xA9, 0xBF, 0x8D, 0x00, 0x40,  // full volume
        0xA9, 0x08, 0x8D, 0x01, 0x40,  // no sweep
        0xA9, 0xFD, 0x8D, 0x02, 0x40,  // 440 Hz
        0xA9, 0x00, 0x8D, 0x03, 0x40,  // go
        0x4C, 0x19, 0x80,              // loop: JMP loop
    }));
    console.runFrame();
    console.takeSamples();
    size_t samples = 0;
    float loudest = 0;
    for (int i = 0; i < 60; i++) {
        console.runFrame();
        for (float sample : console.takeSamples()) {
            samples++;
            loudest = std::max(loudest, std::abs(sample));
        }
    }
    EXPECT_NEAR(static_cast<double>(samples), 60 / 60.0988 * kSampleRate, 10);
    EXPECT_GT(loudest, 0.05f);
    EXPECT_LT(loudest, 1.0f);
}
