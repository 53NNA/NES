#include "src/memory/nes_bus.h"

#include <gtest/gtest.h>

#include <vector>

#include "src/cpu/cpu.h"
#include "src/memory/flat_memory.h"

// Stands in for real hardware and remembers how it was used.
class FakeDevice : public Bus {
  public:
    explicit FakeDevice(uint8_t valueToReturn) : valueToReturn_(valueToReturn) {}

    uint8_t read(uint16_t address) override {
        accesses++;
        lastAddress = address;
        return valueToReturn_;
    }

    void write(uint16_t address, uint8_t value) override {
        accesses++;
        lastAddress = address;
        lastWritten = value;
    }

    int accesses = 0;
    uint16_t lastAddress = 0;
    uint8_t lastWritten = 0;

  private:
    uint8_t valueToReturn_;
};

class NesBusTest : public ::testing::Test {
  protected:
    void SetUp() override {
        bus.connectPpu(&ppu);
        bus.connectApuAndControllers(&apuAndControllers);
        bus.connectOamDma(&oamDma);
        bus.connectCartridge(&cartridge);
    }

    // Reads and writes `address`, and checks that only `device` noticed and that
    // it saw `expectedAddress`.
    void expectReaches(uint16_t address, FakeDevice& device, uint8_t deviceValue,
                       uint16_t expectedAddress) {
        SCOPED_TRACE(::testing::Message() << "address 0x" << std::hex << address);
        int deviceBefore = device.accesses;
        int totalBefore = totalAccesses();

        EXPECT_EQ(bus.read(address), deviceValue);
        EXPECT_EQ(device.lastAddress, expectedAddress);

        device.lastAddress = 0;
        bus.write(address, 0x5A);
        EXPECT_EQ(device.lastAddress, expectedAddress);
        EXPECT_EQ(device.lastWritten, 0x5A);

        EXPECT_EQ(device.accesses, deviceBefore + 2);
        EXPECT_EQ(totalAccesses(), totalBefore + 2);
    }

    int totalAccesses() const {
        return ppu.accesses + apuAndControllers.accesses + oamDma.accesses + cartridge.accesses;
    }

    FakeDevice ppu{0x11};
    FakeDevice apuAndControllers{0x22};
    FakeDevice cartridge{0x33};
    FakeDevice oamDma{0x44};
    NesBus bus;
};

TEST_F(NesBusTest, RamRepeatsFourTimes) {
    const std::vector<uint16_t> mirrors = {0x0000, 0x0800, 0x1000, 0x1800};
    uint8_t value = 1;
    for (uint16_t writeAt : mirrors) {
        bus.write(writeAt, value);
        for (uint16_t readAt : mirrors) {
            EXPECT_EQ(bus.read(readAt), value);
        }
        value++;
    }
    EXPECT_EQ(totalAccesses(), 0);
}

TEST_F(NesBusTest, AllTwoKilobytesOfRamAreSeparate) {
    // 251 is prime, so the pattern does not line up with any power of two.
    for (int address = 0; address < 2048; address++) {
        bus.write(address, address % 251);
    }
    for (int address = 0; address < 2048; address++) {
        ASSERT_EQ(bus.read(address), address % 251) << "address " << address;
    }
}

TEST_F(NesBusTest, LastRamAddressIsStillRam) {
    bus.write(0x1FFF, 0x42);
    EXPECT_EQ(bus.read(0x07FF), 0x42);
    EXPECT_EQ(totalAccesses(), 0);
}

TEST_F(NesBusTest, PpuRegistersRepeatEveryEightBytes) {
    expectReaches(0x2000, ppu, 0x11, 0x2000);
    expectReaches(0x2007, ppu, 0x11, 0x2007);
    expectReaches(0x2008, ppu, 0x11, 0x2000);
    expectReaches(0x3FF8, ppu, 0x11, 0x2000);
    expectReaches(0x3FFF, ppu, 0x11, 0x2007);
}

TEST_F(NesBusTest, ApuAndControllersSeeTheFullAddress) {
    expectReaches(0x4000, apuAndControllers, 0x22, 0x4000);
    expectReaches(0x4016, apuAndControllers, 0x22, 0x4016);
    expectReaches(0x4017, apuAndControllers, 0x22, 0x4017);
}

TEST_F(NesBusTest, CartridgeSeesTheFullAddress) {
    expectReaches(0x4020, cartridge, 0x33, 0x4020);
    expectReaches(0x8000, cartridge, 0x33, 0x8000);
    expectReaches(0xFFFF, cartridge, 0x33, 0xFFFF);
}

TEST_F(NesBusTest, NothingAnswersAtTheTestRegisters) {
    bus.write(0x0000, 0x77);
    bus.read(0x0000);
    EXPECT_EQ(bus.read(0x4018), 0x77);
    EXPECT_EQ(bus.read(0x401F), 0x77);
    bus.write(0x4018, 0x01);
    bus.write(0x401F, 0x02);
    EXPECT_EQ(totalAccesses(), 0);
}

// The next four tests together check every one of the 65,536 addresses.

TEST_F(NesBusTest, EveryRamAddressMapsToTheRightByte) {
    for (int address = 0x0000; address <= 0x1FFF; address++) {
        int original = address % 0x0800;
        uint8_t value = address % 251;

        bus.write(original, value + 1);  // Make sure an old value cannot pass.
        bus.write(address, value);
        ASSERT_EQ(bus.read(original), value) << "address " << address;

        bus.write(original, value + 2);
        ASSERT_EQ(bus.read(address), uint8_t(value + 2)) << "address " << address;
    }
    EXPECT_EQ(totalAccesses(), 0);
}

TEST_F(NesBusTest, EveryPpuAddressMapsToTheRightRegister) {
    for (int address = 0x2000; address <= 0x3FFF; address++) {
        expectReaches(address, ppu, 0x11, 0x2000 + address % 8);
        ASSERT_FALSE(HasFailure());  // Stop at the first wrong address.
    }
}

TEST_F(NesBusTest, EveryApuAndControllerAddressIsPassedOnUnchanged) {
    for (int address = 0x4000; address <= 0x4017; address++) {
        if (address == 0x4014) {
            expectReaches(address, oamDma, 0x44, address);
        } else {
            expectReaches(address, apuAndControllers, 0x22, address);
        }
        ASSERT_FALSE(HasFailure());
    }
    for (int address = 0x4018; address <= 0x401F; address++) {
        int before = totalAccesses();
        bus.read(address);
        bus.write(address, 0x01);
        ASSERT_EQ(totalAccesses(), before) << "address " << address;
    }
}

TEST_F(NesBusTest, EveryCartridgeAddressIsPassedOnUnchanged) {
    for (int address = 0x4020; address <= 0xFFFF; address++) {
        expectReaches(address, cartridge, 0x33, address);
        ASSERT_FALSE(HasFailure());
    }
}

TEST_F(NesBusTest, WritingToADeviceDoesNotChangeRam) {
    for (int address = 0; address < 0x0800; address++) {
        bus.write(address, 0xAA);
    }
    for (int address = 0x2000; address <= 0xFFFF; address++) {
        bus.write(address, 0x55);
    }
    for (int address = 0; address < 0x0800; address++) {
        ASSERT_EQ(bus.read(address), 0xAA) << "address " << address;
    }
}

TEST_F(NesBusTest, UnconnectedReadsReturnTheLastValueOnTheBus) {
    EXPECT_EQ(bus.read(0x2000), 0x11);
    bus.connectPpu(nullptr);
    bus.connectCartridge(nullptr);

    EXPECT_EQ(bus.read(0x8000), 0x11);  // left over from a device read
    bus.write(0x0000, 0x44);
    EXPECT_EQ(bus.read(0x8000), 0x44);  // left over from a write
    bus.write(0x0001, 0x55);
    bus.read(0x0000);
    EXPECT_EQ(bus.read(0x2000), 0x44);  // left over from a RAM read
}

TEST(NesBus, WorksWithNothingConnected) {
    NesBus bus;
    bus.write(0x0000, 0x42);
    bus.write(0x2000, 0x01);
    bus.write(0x4000, 0x02);
    bus.write(0x8000, 0x03);
    EXPECT_EQ(bus.read(0x8000), 0x03);
    EXPECT_EQ(bus.read(0x0000), 0x42);
}

// The CPU does not know which kind of bus it is attached to.
TEST(NesBus, CpuRunsAProgramFromTheCartridge) {
    const std::vector<uint8_t> program = {
        0xA9, 0x42,        // LDA #$42
        0x85, 0x10,        // STA $10
        0xA9, 0x00,        // LDA #$00
        0xAE, 0x10, 0x08,  // LDX $0810, a mirror of $0010
    };
    FlatMemory cartridge;
    uint16_t address = 0x8000;
    for (uint8_t byte : program) {
        cartridge.write(address, byte);
        address++;
    }
    cartridge.write(kResetVector, 0x00);
    cartridge.write(kResetVector + 1, 0x80);

    NesBus bus;
    bus.connectCartridge(&cartridge);
    Cpu cpu(bus);
    cpu.reset();
    EXPECT_EQ(cpu.reg.pc, 0x8000);

    for (int i = 0; i < 4; i++) {
        cpu.step();
    }
    EXPECT_EQ(cpu.reg.x, 0x42);
    EXPECT_EQ(cartridge.read(0x0010), 0x00);  // The store went to RAM instead.
}
