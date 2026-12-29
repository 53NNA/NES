#include "src/console/console.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <vector>

#include "tests/cartridge/expect_error.h"

namespace {

constexpr uint16_t kProgram = 0x8000;
constexpr uint16_t kNmiHandler = 0x9000;
constexpr uint16_t kIrqHandler = 0xA000;

// A made-up device on the IRQ wire. The console itself controls the real ones.
constexpr IrqSource kTestDevice = static_cast<IrqSource>(1 << 7);

// 32 KB of program ROM with `program` at $8000. Both interrupt handlers are RTI.
std::vector<uint8_t> makePrgRom(const std::vector<uint8_t>& program) {
    std::vector<uint8_t> rom(32768, 0xEA);  // NOP everywhere else
    std::copy(program.begin(), program.end(), rom.begin());
    rom[kNmiHandler - 0x8000] = 0x40;
    rom[kIrqHandler - 0x8000] = 0x40;
    const std::vector<uint8_t> vectors = {
        kNmiHandler & 0xFF, kNmiHandler >> 8,  // $FFFA
        kProgram & 0xFF,    kProgram >> 8,     // $FFFC
        kIrqHandler & 0xFF, kIrqHandler >> 8,  // $FFFE
    };
    std::copy(vectors.begin(), vectors.end(), rom.end() - 6);
    return rom;
}

Cartridge makeCartridge(const std::vector<uint8_t>& program) {
    Cartridge cartridge;
    cartridge.prgRom = makePrgRom(program);
    cartridge.chr.resize(8192);
    cartridge.prgRam.resize(8192);
    return cartridge;
}

// Test data for sprite memory, which has no room for bits 2-4 of the third byte
// of each sprite.
uint8_t spriteByte(int i) { return i % 4 == 2 ? i & 0xE3 : i; }

std::array<uint8_t, 256> spriteBytes(Console& console) {
    std::array<uint8_t, 256> bytes;
    for (int i = 0; i < 256; i++) {
        bytes[i] = console.ppu().spriteMemory().at(i);
    }
    return bytes;
}

}  // namespace

TEST(Console, StartsAtTheResetAddress) {
    Console console(makeCartridge({}));
    EXPECT_EQ(console.cpu().reg.pc, kProgram);
    EXPECT_EQ(console.cpu().reg.sp, 0xFD);
    EXPECT_EQ(console.cpuCycles(), 7u);  // The reset itself takes 7 cycles.
}

TEST(Console, LoadsARomFromDisk) {
    const std::string path = ::testing::TempDir() + "console_test.nes";
    std::vector<uint8_t> file = {'N', 'E', 'S', 0x1A, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    std::vector<uint8_t> prg = makePrgRom({0xA9, 0x42});  // LDA #$42
    file.insert(file.end(), prg.begin(), prg.end());
    std::ofstream(path, std::ios::binary)
        .write(reinterpret_cast<const char*>(file.data()), file.size());

    Console console(path, ::testing::TempDir());
    std::remove(path.c_str());
    console.step();
    EXPECT_EQ(console.cpu().reg.a, 0x42);
}

TEST(Console, ReportsRomsItCannotRun) {
    expectError([] { Console console("missing.nes", "saves"); }, "cannot open");

    Cartridge cartridge = makeCartridge({});
    cartridge.mapperId = 99;
    expectError([&] { Console console(cartridge); }, "mapper 99");
}

TEST(Console, StepRunsOneInstructionAndAddsUpCycles) {
    Console console(makeCartridge({
        0xA9,
        0x42,  // LDA #$42   2 cycles
        0x85,
        0x10,  // STA $10    3 cycles
        0xEE,
        0x10,
        0x00,  // INC $0010  6 cycles
    }));
    EXPECT_EQ(console.step(), 2);
    EXPECT_EQ(console.cpu().reg.pc, 0x8002);
    EXPECT_EQ(console.cpuCycles(), 7u + 2u);
    EXPECT_EQ(console.step(), 3);
    EXPECT_EQ(console.step(), 6);
    EXPECT_EQ(console.cpuCycles(), 7u + 11u);
    EXPECT_EQ(console.bus().read(0x0010), 0x43);
}

TEST(Console, ResetRestartsTheProgramAndKeepsRamAndTime) {
    Console console(makeCartridge({0xEA}));
    console.bus().write(0x0010, 0x42);
    console.step();
    console.interrupts().setNmi(true);
    console.reset();

    EXPECT_EQ(console.cpu().reg.pc, kProgram);
    EXPECT_EQ(console.bus().read(0x0010), 0x42);
    EXPECT_EQ(console.cpuCycles(), 7u + 2u + 7u);

    console.step();  // The NMI from before the reset is forgotten.
    EXPECT_EQ(console.cpu().reg.pc, kProgram + 1);
}

TEST(Console, NmiRunsTheHandlerOnce) {
    Console console(makeCartridge({}));
    console.interrupts().setNmi(true);

    EXPECT_EQ(console.step(), 7);
    EXPECT_EQ(console.cpu().reg.pc, kNmiHandler);
    EXPECT_EQ(console.cpuCycles(), 7u + 7u);

    console.step();  // RTI
    EXPECT_EQ(console.cpu().reg.pc, kProgram);
    console.step();  // It does not fire again.
    EXPECT_EQ(console.cpu().reg.pc, kProgram + 1);
}

TEST(Console, IrqWaitsUntilTheProgramAllowsIt) {
    Console console(makeCartridge({0xEA, 0x58}));  // NOP, CLI
    console.interrupts().setIrq(kTestDevice, true);

    EXPECT_EQ(console.step(), 2);  // IRQs are off after a reset, so NOP runs.
    EXPECT_EQ(console.step(), 2);  // CLI
    EXPECT_EQ(console.step(), 7);
    EXPECT_EQ(console.cpu().reg.pc, kIrqHandler);

    // The device lets go, so the program carries on after the handler.
    console.interrupts().setIrq(kTestDevice, false);
    console.step();  // RTI
    console.step();  // NOP
    EXPECT_EQ(console.cpu().reg.pc, kProgram + 3);
}

TEST(Console, IrqRunsAgainIfTheDeviceDoesNotLetGo) {
    Console console(makeCartridge({}));
    console.cpu().reg.setFlag(kInterruptDisable, false);
    console.interrupts().setIrq(kTestDevice, true);
    console.step();
    console.step();  // RTI
    EXPECT_EQ(console.cpu().reg.pc, kProgram);
    console.step();
    EXPECT_EQ(console.cpu().reg.pc, kIrqHandler);
}

TEST(Console, NmiGoesFirstAndTheIrqIsNotLost) {
    Console console(makeCartridge({}));
    console.cpu().reg.setFlag(kInterruptDisable, false);
    console.interrupts().setIrq(kTestDevice, true);
    console.interrupts().setNmi(true);

    console.step();
    EXPECT_EQ(console.cpu().reg.pc, kNmiHandler);
    console.step();  // RTI
    console.step();
    EXPECT_EQ(console.cpu().reg.pc, kIrqHandler);
}

TEST(Console, DmaCopiesSpritesAndPausesTheCpu) {
    Console console(makeCartridge({
        0xA9,
        0x02,  // LDA #$02
        0x8D,
        0x14,
        0x40,  // STA $4014
        0xEA,  // NOP
    }));
    std::array<uint8_t, 256> sprites;
    for (int i = 0; i < 256; i++) {
        sprites[i] = spriteByte(i);
        console.bus().write(0x0200 + i, spriteByte(i));
    }

    console.step();
    // Reset 7, LDA 2 and STA 4 make 13. That is odd, so the DMA takes 514.
    EXPECT_EQ(console.step(), 4 + 514);
    EXPECT_EQ(console.cpuCycles(), 13u + 514u);
    EXPECT_EQ(spriteBytes(console), sprites);

    // The copy happens only once, so later changes to RAM do not show up.
    console.bus().write(0x0200, 0x99);
    EXPECT_EQ(console.step(), 2);
    EXPECT_EQ(spriteBytes(console), sprites);
}

TEST(Console, DmaStartsAtTheChosenPlaceInSpriteMemory) {
    Console console(makeCartridge({
        0xA9,
        0x10,  // LDA #$10
        0x8D,
        0x03,
        0x20,  // STA $2003  start at position $10
        0xA9,
        0x02,  // LDA #$02
        0x8D,
        0x14,
        0x40,  // STA $4014
    }));
    for (int i = 0; i < 256; i++) {
        console.bus().write(0x0200 + i, spriteByte(i));
    }
    for (int i = 0; i < 4; i++) {
        console.step();
    }
    for (int i = 0; i < 256; i++) {
        int position = (0x10 + i) % 256;  // It wraps at the end.
        ASSERT_EQ(spriteBytes(console)[position], spriteByte(i)) << "position " << position;
    }
}

TEST(Console, ProgramWaitsForVerticalBlank) {
    // Almost every NES game starts with this loop.
    Console console(makeCartridge({
        0xAD,
        0x02,
        0x20,  // wait: LDA $2002
        0x10,
        0xFB,  //       BPL wait   loop while bit 7 is 0
    }));
    while (console.cpu().reg.pc != kProgram + 5) {
        console.step();
        ASSERT_LT(console.cpuCycles(), 100000u) << "vertical blank never came";
    }
    // It starts on line 241, dot 1. There are 341 dots in a line and 3 in a CPU
    // cycle. The loop takes 7 cycles, so it notices a little later.
    uint64_t start = (241 * 341 + 1) / 3;
    EXPECT_GE(console.cpuCycles(), start);
    EXPECT_LE(console.cpuCycles(), start + 10);
}

TEST(Console, VerticalBlankInterruptsTheProgramOncePerFrame) {
    Console console(makeCartridge({
        0xA9,
        0x80,  //       LDA #$80
        0x8D,
        0x00,
        0x20,  //       STA $2000  ask for an NMI
        0x4C,
        0x05,
        0x80,  // loop: JMP loop
    }));
    std::vector<uint64_t> times;
    while (console.cpuCycles() < 5 * 29781) {
        console.step();
        if (console.cpu().reg.pc == kNmiHandler) {
            times.push_back(console.cpuCycles());
        }
    }
    ASSERT_EQ(times.size(), 5u);
    for (size_t i = 1; i < times.size(); i++) {
        // A frame is 341 * 262 / 3 = 29780.67 cycles, give or take one JMP.
        EXPECT_NEAR(static_cast<double>(times[i] - times[i - 1]), 29780.67, 4.0);
    }
}

TEST(Console, DmaIsOneCycleShorterWhenItStartsOnAnEvenCycle) {
    Console console(makeCartridge({
        0xA5,
        0x00,  // LDA $00    3 cycles instead of 2
        0x8D,
        0x14,
        0x40,  // STA $4014
    }));
    console.step();
    EXPECT_EQ(console.step(), 4 + 513);
}

TEST(Console, DmaStartsAfterTheInstructionThatAskedForIt) {
    Console console(makeCartridge({
        0xA2,
        0x14,  // LDX #$14
        0x9D,
        0x00,
        0x40,  // STA $4000,X  writes to $4014 in 5 cycles
    }));
    console.step();
    // Reset 7, LDX 2 and STA 5 make 14. That is even, so the DMA takes 513.
    EXPECT_EQ(console.step(), 5 + 513);
}

TEST(Console, ProgramReadsBothControllers) {
    // The usual way NES games read a controller. Each button ends up as one bit,
    // with A in the highest one.
    Console console(makeCartridge({
        0xA9, 0x01,        //       LDA #1
        0x8D, 0x16, 0x40,  //       STA $4016  strobe on
        0xA9, 0x00,        //       LDA #0
        0x8D, 0x16, 0x40,  //       STA $4016  strobe off
        0xA2, 0x08,        //       LDX #8
        0xAD, 0x16, 0x40,  // loop: LDA $4016  controller 1
        0x4A,              //       LSR A      button into carry
        0x26, 0x10,        //       ROL $10    carry into $10
        0xAD, 0x17, 0x40,  //       LDA $4017  controller 2
        0x4A,              //       LSR A
        0x26, 0x11,        //       ROL $11
        0xCA,              //       DEX
        0xD0, 0xF1,        //       BNE loop
    }));
    console.controller1().setButton(Button::A, true);
    console.controller1().setButton(Button::Right, true);
    console.controller2().setButton(Button::Start, true);

    // 5 instructions to set up, then 8 loops of 8.
    for (int i = 0; i < 5 + 8 * 8; i++) {
        console.step();
    }
    EXPECT_EQ(console.cpu().reg.x, 0);
    EXPECT_EQ(console.bus().read(0x0010), 0b10000001);
    EXPECT_EQ(console.bus().read(0x0011), 0b00010000);
}

TEST(Console, AJammedCpuStaysJammedUntilReset) {
    Console console(makeCartridge({0x02}));  // JAM
    console.step();
    console.interrupts().setNmi(true);
    EXPECT_EQ(console.step(), 1);  // Time still passes.
    EXPECT_TRUE(console.cpu().jammed());
    console.reset();
    EXPECT_FALSE(console.cpu().jammed());
}

TEST(Console, NmiInTheLastCycleWaitsForOneMoreInstruction) {
    Console console(makeCartridge({
        0xA9,
        0x80,  // LDA #$80
        0x8D,
        0x00,
        0x20,  // STA $2000  ask for an NMI
        0xEA,  // NOP
        0xEA,  // NOP
    }));
    // Vertical blank has already started, so the STA causes an NMI. It does so in
    // its last cycle.
    while (!console.ppu().timing().isAt(245, 0)) {
        console.ppu().tick();
    }
    console.step();
    console.step();
    EXPECT_EQ(console.cpu().reg.pc, kProgram + 5);
    console.step();
    EXPECT_EQ(console.cpu().reg.pc, kProgram + 6);
    console.step();
    EXPECT_EQ(console.cpu().reg.pc, kNmiHandler);
}
