// Ppu::run() must do exactly the same as calling tick() over and over. These tests
// do random things to two PPUs, one of each kind, and compare them.

#include <gtest/gtest.h>

#include <memory>
#include <random>
#include <string>

#include "src/mapper/mmc3.h"
#include "src/ppu/ppu.h"
#include "tests/mapper/test_cartridge.h"

namespace {

// A PPU with a cartridge that counts lines, since that is the hardest to get right.
struct Machine {
    explicit Machine(const Cartridge& cartridge) : mapper(cartridge), ppu(mapper) {}

    // The slow way: one dot at a time. Like a CPU cycle, the cartridge's cycle passes
    // after the second of three dots.
    void tickCycleBegin() {
        ppu.tick();
        ppu.tick();
        mapper.cpuCyclePassed();
    }
    void tickCycles(int cycles) {
        for (int i = 0; i < cycles; i++) {
            tickCycleBegin();
            ppu.tick();
        }
    }

    Mmc3 mapper;
    Ppu ppu;
};

Cartridge randomCartridge(std::mt19937& random) {
    Cartridge cartridge = makeCartridge(4, 4);
    for (uint8_t& byte : cartridge.chr) {
        // Leave many tiles empty, as in a real game.
        byte = random() % 3 == 0 ? random() : 0;
    }
    return cartridge;
}

// What a program might write, with values that matter more often than others.
void randomWrite(std::mt19937& random, uint16_t& address, uint8_t& value) {
    value = random();
    switch (random() % 12) {
        case 0:
            address = 0x2000;
            break;
        case 1:
            address = 0x2001;
            value |= random() % 4 != 0 ? 0x18 : 0;  // Drawing is usually on.
            break;
        case 2:
            address = 0x2005;
            break;
        case 3:
            address = 0x2006;
            break;
        case 4:
            address = 0x2007;
            break;
        case 5:
            address = 0x2003;
            break;
        case 6:
            address = 0xC000;
            value %= 20;
            break;
        case 7:
            address = 0xC001;
            break;
        case 8:
            address = random() % 4 == 0 ? 0xE000 : 0xE001;
            break;
        case 9:
            address = 0x8000 + random() % 2;
            break;
        default:
            address = 0x2004;
            break;
    }
}

void expectSame(Machine& slow, Machine& fast) {
    ASSERT_EQ(slow.ppu.timing().scanline(), fast.ppu.timing().scanline());
    ASSERT_EQ(slow.ppu.timing().dot(), fast.ppu.timing().dot());
    ASSERT_EQ(slow.ppu.finishedPictures(), fast.ppu.finishedPictures());
    ASSERT_EQ(slow.ppu.nmiRequested(), fast.ppu.nmiRequested());
    ASSERT_EQ(slow.mapper.irqRequested(), fast.mapper.irqRequested());
}

void expectSamePicture(const Machine& slow, const Machine& fast) {
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            ASSERT_EQ(slow.ppu.frame().at(x, y), fast.ppu.frame().at(x, y)) << x << ", " << y;
        }
    }
}

class PpuBatchTest : public ::testing::TestWithParam<int> {
  protected:
    void SetUp() override {
        // Fill the nametables, the palettes and the sprites.
        for (int i = 0; i < 0x2000; i++) {
            both(0x2006, (0x2000 + i) >> 8);
            both(0x2006, i & 0xFF);
            both(0x2007, random());
        }
        for (int i = 0; i < 256; i++) {
            both(0x2004, random());
        }
    }

    void both(uint16_t address, uint8_t value) {
        for (Machine* machine : {&slow, &fast}) {
            if (address < 0x8000) {
                machine->ppu.write(address, value);
            } else {
                machine->mapper.write(address, value);
            }
        }
    }

    std::mt19937 random{static_cast<uint32_t>(GetParam())};
    Cartridge cartridge = randomCartridge(random);
    Machine slow{cartridge};
    Machine fast{cartridge};
};

}  // namespace

TEST_P(PpuBatchTest, DoesTheSameAsSingleDots) {
    both(0x2001, 0x1E);
    for (int i = 0; i < 1500; i++) {
        // The CPU uses the bus after two dots of its last cycle.
        int cycles = random() % 4 == 0 ? random() % 3000 : random() % 40;
        slow.tickCycles(cycles);
        slow.tickCycleBegin();
        fast.ppu.run(3 * cycles + 2);
        if (random() % 3 == 0) {
            uint16_t address = random() % 2 == 0 ? 0x2002 : 0x2007;
            ASSERT_EQ(slow.ppu.read(address), fast.ppu.read(address)) << "step " << i;
        } else {
            uint16_t address = 0;
            uint8_t value = 0;
            randomWrite(random, address, value);
            both(address, value);
        }
        slow.ppu.tick();
        fast.ppu.run(1);
        expectSame(slow, fast);
        if (HasFatalFailure()) {
            FAIL() << "after step " << i;
        }
    }
    expectSamePicture(slow, fast);
}

// Nothing may happen earlier than dotsUntilEvent() says.
TEST_P(PpuBatchTest, KnowsForHowLongNothingHappens) {
    both(0x2001, 0x1E);
    for (int i = 0; i < 1500; i++) {
        uint16_t address = 0;
        uint8_t value = 0;
        randomWrite(random, address, value);
        both(address, value);
        slow.ppu.tick();
        slow.tickCycles(random() % 200);

        int cycles = (slow.ppu.dotsUntilEvent() - 1) / 3;
        uint64_t pictures = slow.ppu.finishedPictures();
        bool nmi = slow.ppu.nmiRequested();
        bool irq = slow.mapper.irqRequested();
        slow.tickCycles(cycles);
        ASSERT_EQ(slow.ppu.finishedPictures(), pictures) << "step " << i;
        ASSERT_EQ(slow.ppu.nmiRequested(), nmi) << "step " << i;
        ASSERT_EQ(slow.mapper.irqRequested(), irq) << "step " << i;
        slow.tickCycleBegin();
    }
}

// The CPU may read the status early, or write a sprite early, if the PPU says so.
TEST_P(PpuBatchTest, KnowsWhenTheOrderDoesNotMatter) {
    both(0x2001, 0x1E);
    for (int i = 0; i < 1500; i++) {
        uint16_t address = 0;
        uint8_t value = 0;
        randomWrite(random, address, value);
        both(address, value);
        int cycles = random() % 400;
        for (Machine* machine : {&slow, &fast}) {
            machine->ppu.run(1);
            machine->ppu.run(3 * cycles);
        }

        bool readStatus = random() % 2 == 0;
        int dots =
            readStatus ? slow.ppu.dotsUntilStatusChanges() : slow.ppu.dotsUntilSpriteMemoryIsUsed();
        int wait = dots / 3;
        if (wait == 0) {
            slow.ppu.run(2);
            fast.ppu.run(2);
            continue;
        }
        // `slow` does it at the right time, `fast` right away.
        slow.ppu.run(3 * wait - 1);
        if (readStatus) {
            uint8_t early = fast.ppu.read(0x2002);
            ASSERT_EQ(slow.ppu.read(0x2002), early) << "step " << i;
        } else {
            slow.ppu.write(0x2004, value);
            fast.ppu.write(0x2004, value);
        }
        slow.ppu.run(1);
        fast.ppu.run(3 * wait);
        expectSame(slow, fast);
        for (int j = 0; j < 256; j++) {
            ASSERT_EQ(slow.ppu.spriteMemory().at(j), fast.ppu.spriteMemory().at(j));
        }
        if (HasFatalFailure()) {
            FAIL() << "after step " << i;
        }
        slow.ppu.run(2);
        fast.ppu.run(2);
    }
    expectSamePicture(slow, fast);
}

// Seeds 4 and 30 have found bugs before.
INSTANTIATE_TEST_SUITE_P(Seeds, PpuBatchTest, ::testing::Values(1, 2, 4, 30));
