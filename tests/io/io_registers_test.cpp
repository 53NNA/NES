#include "src/io/io_registers.h"

#include <gtest/gtest.h>

#include <vector>

#include "src/memory/bus.h"

namespace {

// Stands in for the sound chip and remembers which addresses were used.
class FakeApu : public Bus {
  public:
    uint8_t read(uint16_t address) override {
        reads.push_back(address);
        return 0x15;
    }

    void write(uint16_t address, uint8_t value) override {
        writes.push_back(address);
        lastValue = value;
    }

    std::vector<uint16_t> reads;
    std::vector<uint16_t> writes;
    uint8_t lastValue = 0;
};

}  // namespace

class IoRegistersTest : public ::testing::Test {
  protected:
    void SetUp() override { io.connectApu(&apu); }

    void strobe() {
        io.write(0x4016, 1);
        io.write(0x4016, 0);
    }

    Controller controller1;
    Controller controller2;
    OamDma oamDma;
    FakeApu apu;
    IoRegisters io{controller1, controller2, oamDma};
};

TEST_F(IoRegistersTest, EveryWriteReachesTheRightHardware) {
    std::vector<uint16_t> expected;
    for (int address = 0x4000; address <= 0x4017; address++) {
        io.write(address, 0x02);  // Bit 0 is off, so this never strobes.
        if (address != 0x4014 && address != 0x4016) {
            expected.push_back(address);
        }
        EXPECT_EQ(oamDma.pending(), address >= 0x4014) << "address " << address;
    }
    EXPECT_EQ(apu.writes, expected);
    EXPECT_EQ(apu.lastValue, 0x02);
}

TEST_F(IoRegistersTest, OnlyTheStatusRegisterIsReadFromTheApu) {
    for (int address = 0x4000; address <= 0x4014; address++) {
        EXPECT_EQ(io.read(address), 0x40) << "address " << address;
    }
    EXPECT_TRUE(apu.reads.empty());
    EXPECT_FALSE(oamDma.pending());

    EXPECT_EQ(io.read(0x4015), 0x15);
    io.read(0x4016);
    io.read(0x4017);
    EXPECT_EQ(apu.reads, std::vector<uint16_t>{0x4015});
}

TEST_F(IoRegistersTest, EachControllerHasItsOwnAddress) {
    controller1.setButton(Button::A, true);
    controller2.setButton(Button::B, true);
    strobe();
    EXPECT_EQ(io.read(0x4016), 0x41);  // controller 1: A
    EXPECT_EQ(io.read(0x4016), 0x40);  // controller 1: B
    EXPECT_EQ(io.read(0x4017), 0x40);  // controller 2: A
    EXPECT_EQ(io.read(0x4017), 0x41);  // controller 2: B
}

TEST_F(IoRegistersTest, StrobeIsOnlyTheLowestBit) {
    controller1.setButton(Button::A, true);
    strobe();
    EXPECT_EQ(io.read(0x4016), 0x41);

    io.write(0x4016, 0xFE);  // Not a strobe, so the next button is B.
    EXPECT_EQ(io.read(0x4016), 0x40);

    io.write(0x4016, 0xFF);  // A strobe, so it is A again.
    EXPECT_EQ(io.read(0x4016), 0x41);
    EXPECT_EQ(io.read(0x4016), 0x41);
}

TEST_F(IoRegistersTest, WritingTo4017DoesNotStrobe) {
    controller2.setButton(Button::A, true);
    strobe();
    EXPECT_EQ(io.read(0x4017), 0x41);
    io.write(0x4017, 1);
    io.write(0x4017, 0);
    EXPECT_EQ(io.read(0x4017), 0x40);
}

TEST_F(IoRegistersTest, OtherAddressesDoNothing) {
    io.write(0x3FFF, 0x01);
    io.write(0x4018, 0x01);
    EXPECT_TRUE(apu.writes.empty());
    EXPECT_FALSE(oamDma.pending());
}

TEST_F(IoRegistersTest, WorksWithoutAnApu) {
    io.connectApu(nullptr);
    io.write(0x4000, 0x01);
    io.write(0x4015, 0x01);
    io.write(0x4017, 0x01);
    EXPECT_EQ(io.read(0x4015), 0x40);
    EXPECT_TRUE(apu.writes.empty());
    EXPECT_TRUE(apu.reads.empty());
}
