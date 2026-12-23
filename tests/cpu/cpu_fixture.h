#pragma once

#include <gtest/gtest.h>

#include <vector>

#include "src/cpu/cpu.h"
#include "src/memory/flat_memory.h"

// A CPU attached to plain RAM, ready to run a program loaded at $8000.
class CpuTest : public ::testing::Test {
  protected:
    void SetUp() override {
        writeWord(kResetVector, 0x8000);
        cpu.reset();
    }

    void load(const std::vector<uint8_t>& program, uint16_t address = 0x8000) {
        for (uint8_t byte : program) {
            memory.write(address, byte);
            address++;
        }
    }

    // Puts one instruction at $8000, runs it, and returns the cycles it took.
    int run(const std::vector<uint8_t>& instruction) {
        load(instruction);
        cpu.reg.pc = 0x8000;
        return cpu.step();
    }

    void writeWord(uint16_t address, uint16_t value) {
        memory.write(address, value & 0xFF);
        memory.write(address + 1, value >> 8);
    }

    void expectFlags(bool carry, bool zero, bool overflow, bool negative) {
        EXPECT_EQ(cpu.reg.flag(kCarry), carry) << "carry";
        EXPECT_EQ(cpu.reg.flag(kZero), zero) << "zero";
        EXPECT_EQ(cpu.reg.flag(kOverflow), overflow) << "overflow";
        EXPECT_EQ(cpu.reg.flag(kNegative), negative) << "negative";
    }

    FlatMemory memory;
    Cpu cpu{memory};
};
