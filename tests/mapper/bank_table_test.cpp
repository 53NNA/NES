// The bank table must always agree with the mapper.

#include "src/mapper/bank_table.h"

#include <gtest/gtest.h>

#include <random>

#include "src/mapper/mapper_factory.h"
#include "tests/mapper/test_cartridge.h"

namespace {

// Every byte depends on its position, so a wrong bank shows.
void number(std::vector<uint8_t>& bytes) {
    for (size_t i = 0; i < bytes.size(); i++) {
        bytes[i] = (i * 31) ^ (i >> 8) ^ (i >> 13);
    }
}

void expectTableAgrees(Mapper& mapper, const BankTable& table) {
    for (int address = 0x8000; address <= 0xFFFF; address += 0xFF) {
        ASSERT_EQ(table.readPrg(address), mapper.read(address)) << address;
    }
    for (int address = 0; address < 0x2000; address += 0x1F) {
        ASSERT_EQ(table.readChr(address), mapper.readChr(address)) << address;
    }
    for (int i = 0; i < 4; i++) {
        ASSERT_EQ(table.nametables[i], nametableStart(mapper.mirroring(), i)) << i;
    }
}

}  // namespace

class BankTableTest : public ::testing::TestWithParam<int> {};

TEST_P(BankTableTest, AgreesWithTheMapperAfterEveryWrite) {
    std::mt19937 random(1);
    for (int prgBanks : {1, 2, 8}) {
        Cartridge cartridge = makeCartridge(prgBanks, 4);
        cartridge.mapperId = GetParam();
        number(cartridge.prgRom);
        number(cartridge.chr);
        std::unique_ptr<Mapper> mapper = createMapper(cartridge);
        const BankTable& table = mapper->keepBankTable();
        expectTableAgrees(*mapper, table);
        for (int i = 0; i < 300; i++) {
            mapper->write(0x8000 + random() % 0x8000, random());
            expectTableAgrees(*mapper, table);
            if (HasFatalFailure()) {
                FAIL() << "after write " << i << " with " << prgBanks << " banks";
            }
        }
    }
}

INSTANTIATE_TEST_SUITE_P(Mappers, BankTableTest, ::testing::Values(0, 1, 2, 3, 4, 7));

TEST(BankTable, SeesWhatTheProgramWritesToChrRam) {
    Cartridge cartridge = makeCartridge(1, 1);
    cartridge.chrIsRam = true;
    std::unique_ptr<Mapper> mapper = createMapper(cartridge);
    const BankTable& table = mapper->keepBankTable();
    mapper->writeChr(0x1234, 0x56);
    EXPECT_EQ(table.readChr(0x1234), 0x56);
}
