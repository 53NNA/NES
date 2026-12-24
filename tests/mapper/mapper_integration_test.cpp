// Everything built so far working together: a .nes file is parsed, given a
// mapper, plugged into the bus, and run by the CPU.

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include "src/cartridge/ines_loader.h"
#include "src/cpu/cpu.h"
#include "src/mapper/mapper_factory.h"
#include "src/memory/nes_bus.h"

TEST(MapperIntegration, CpuSwitchesBanksOnAUxromCartridge) {
    constexpr size_t kBankSize = 16384;

    // Header: 4 PRG banks, no CHR ROM (so CHR RAM), mapper 2.
    std::vector<uint8_t> file = {'N', 'E', 'S', 0x1A, 4, 0, 0x20, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    std::vector<uint8_t> prg(4 * kBankSize);
    for (int bank = 0; bank < 4; bank++) {
        prg[bank * kBankSize] = 0xB0 + bank;  // the first byte says which bank it is
    }

    // Copies the first byte of each bank into RAM at $10-$13.
    const std::vector<uint8_t> program = {
        0xA2, 0x00,        //       LDX #0
        0x8A,              // loop: TXA
        0x9D, 0x00, 0xC1,  //       STA $C100,X   select bank X
        0xAD, 0x00, 0x80,  //       LDA $8000     read from it
        0x95, 0x10,        //       STA $10,X
        0xE8,              //       INX
        0xE0, 0x04,        //       CPX #4
        0xD0, 0xF2,        //       BNE loop
    };
    // The program lives in the last bank, which is always at $C000. Skip the
    // first byte, because it holds the bank's label.
    size_t lastBank = 3 * kBankSize;
    std::copy(program.begin(), program.end(), prg.begin() + lastBank + 1);
    // $C100-$C103 hold 0-3. Writing X over the same value avoids bus conflicts.
    for (int i = 0; i < 4; i++) {
        prg[lastBank + 0x100 + i] = i;
    }
    // The reset address is $C001.
    prg[lastBank + 0x3FFC] = 0x01;
    prg[lastBank + 0x3FFD] = 0xC0;
    file.insert(file.end(), prg.begin(), prg.end());

    std::unique_ptr<Mapper> mapper = createMapper(parseInes(file));
    NesBus bus;
    bus.connectCartridge(mapper.get());
    Cpu cpu(bus);
    cpu.reset();
    EXPECT_EQ(cpu.reg.pc, 0xC001);

    // One LDX, then 4 loops of 7 instructions.
    for (int i = 0; i < 1 + 4 * 7; i++) {
        cpu.step();
    }

    EXPECT_EQ(cpu.reg.pc, 0xC001 + program.size());
    EXPECT_EQ(bus.read(0x0010), 0xB0);
    EXPECT_EQ(bus.read(0x0011), 0xB1);
    EXPECT_EQ(bus.read(0x0012), 0xB2);
    EXPECT_EQ(bus.read(0x0013), 0xB3);
}
