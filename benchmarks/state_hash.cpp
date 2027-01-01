#include "benchmarks/state_hash.h"

void Hash::add(const void* data, size_t size) {
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    for (size_t i = 0; i < size; i++) {
        value_ = (value_ ^ bytes[i]) * 0x100000001b3;
    }
}

void Hash::addNumber(uint64_t number) { add(&number, sizeof(number)); }

uint64_t Hash::value() const { return value_; }

StateHashes hashState(Console& console, const std::vector<float>& samples) {
    Hash picture;
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            uint8_t color = console.frame().at(x, y);
            picture.add(&color, 1);
        }
    }

    Hash sound;
    sound.addNumber(samples.size());
    sound.add(samples.data(), samples.size() * sizeof(float));

    Hash cpu;
    const Registers& reg = console.cpu().reg;
    for (uint64_t number : {uint64_t{reg.a}, uint64_t{reg.x}, uint64_t{reg.y}, uint64_t{reg.sp},
                            uint64_t{reg.status}, uint64_t{reg.pc}, console.cpuCycles()}) {
        cpu.addNumber(number);
    }

    Hash memory;
    for (int address = 0; address < 0x0800; address++) {
        memory.addNumber(console.bus().read(address));
    }
    for (int address = 0x6000; address < 0x8000; address++) {
        memory.addNumber(console.bus().read(address));
    }

    Hash ppu;
    for (int address = 0; address < 0x3F20; address++) {
        ppu.addNumber(console.ppu().memory().read(address));
    }
    for (int i = 0; i < 256; i++) {
        ppu.addNumber(console.ppu().spriteMemory().at(i));
    }
    ppu.addNumber(console.ppu().timing().scanline());
    ppu.addNumber(console.ppu().timing().dot());
    ppu.addNumber(console.ppu().finishedPictures());
    ppu.addNumber(console.ppu().nmiRequested());
    ppu.addNumber(console.apu().dmc().output());

    return {picture.value(), sound.value(), cpu.value(), memory.value(), ppu.value()};
}
