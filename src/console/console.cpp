#include "src/console/console.h"

#include <exception>
#include <iostream>
#include <utility>

#include "src/cartridge/ines_loader.h"
#include "src/mapper/mapper_factory.h"
#include "src/save/save_file.h"

namespace {

Cartridge restoreSave(Cartridge cartridge, const std::string& savePath) {
    if (!savePath.empty()) {
        readSaveFile(savePath, cartridge.prgRam);
    }
    return cartridge;
}

}  // namespace

Console::Console(const std::string& romPath, const std::string& saveFolder)
    : Console(loadInesFile(romPath), savePathFor(romPath, saveFolder)) {}

Console::Console(Cartridge cartridge, const std::string& savePath)
    : savePath_(cartridge.hasBattery ? savePath : ""),
      mapper_(createMapper(restoreSave(std::move(cartridge), savePath_))),
      lastSavedRam_(mapper_->prgRam()),
      ppu_(*mapper_),
      ioRegisters_(controller1_, controller2_, oamDma_),
      clock_(ppu_, interrupts_),
      clockedBus_(bus_, clock_),
      cpu_(clockedBus_) {
    bus_.connectCartridge(mapper_.get());
    bus_.connectIoRegisters(&ioRegisters_);
    bus_.connectPpu(&ppu_);
    reset();
}

Console::~Console() {
    // A destructor must not throw, so all we can do is report the problem.
    try {
        saveGame();
    } catch (const std::exception& error) {
        std::cerr << "Your progress was not saved: " << error.what() << std::endl;
    }
}

void Console::saveGame() {
    if (savePath_.empty() || mapper_->prgRam() == lastSavedRam_) {
        return;
    }
    writeSaveFile(savePath_, mapper_->prgRam());
    lastSavedRam_ = mapper_->prgRam();
}

void Console::reset() {
    interrupts_.takeNmi();  // Forget an NMI from before the reset.
    ppu_.reset();
    uint64_t start = clock_.cycles();
    clock_.runUntil(start + cpu_.reset());
}

int Console::step() {
    uint64_t start = clock_.cycles();

    // Time already passes while the CPU uses the bus. runUntil() adds the cycles
    // in which it was only thinking.
    int cycles = handleInterrupt();
    if (cycles == 0) {
        cycles = cpu_.step();
    }
    clock_.runUntil(start + cycles);

    if (oamDma_.pending()) {
        uint64_t dmaStart = clock_.cycles();
        clock_.runUntil(dmaStart + oamDma_.run(clockedBus_, dmaStart));
    }
    return static_cast<int>(clock_.cycles() - start);
}

void Console::runFrame() {
    uint64_t finished = ppu_.finishedPictures();
    while (ppu_.finishedPictures() == finished) {
        step();
    }
}

const Frame& Console::frame() const { return ppu_.frame(); }

int Console::handleInterrupt() {
    // NMI goes first if both arrive together. The IRQ is not lost: its line
    // stays on until the device that asked for it has been dealt with.
    if (!clock_.nmiJustArrived() && interrupts_.takeNmi()) {
        return cpu_.nmi();
    }
    if (interrupts_.irqRequested()) {
        return cpu_.irq();  // 0 if the program has turned IRQs off
    }
    return 0;
}

uint64_t Console::cpuCycles() const { return clock_.cycles(); }

Controller& Console::controller1() { return controller1_; }

Controller& Console::controller2() { return controller2_; }

Cpu& Console::cpu() { return cpu_; }

NesBus& Console::bus() { return bus_; }

Ppu& Console::ppu() { return ppu_; }

InterruptLines& Console::interrupts() { return interrupts_; }
