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
      clock_(ppu_, apu_, *mapper_, interrupts_),
      clockedBus_(bus_, clock_, apu_.dmc()),
      cpu_(clockedBus_) {
    bus_.connectCartridge(mapper_.get());
    bus_.connectIoRegisters(&ioRegisters_);
    bus_.connectPpu(&ppu_);
    ioRegisters_.connectApu(&apu_);
    bus_.useBankTable(mapper_->keepBankTable());
    ppu_.useBankTable(mapper_->keepBankTable());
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
    apu_.reset();
    uint64_t start = clock_.cycles();
    uint64_t waited = clockedBus_.waitedCycles();
    finishCycles(start, cpu_.reset(), waited);
}

int Console::step() {
    uint64_t start = clock_.cycles();
    uint64_t waited = clockedBus_.waitedCycles();

    int cycles = handleInterrupt();
    if (cycles == 0) {
        cycles = cpu_.step();
    }
    finishCycles(start, cycles, waited);

    if (oamDma_.pending()) {
        uint64_t dmaStart = clock_.cycles();
        waited = clockedBus_.waitedCycles();
        finishCycles(dmaStart, oamDma_.run(clockedBus_, dmaStart), waited);
    }
    return static_cast<int>(clock_.cycles() - start);
}

void Console::finishCycles(uint64_t start, int cycles, uint64_t waitedBefore) {
    uint64_t passed = clock_.cycles() - start - (clockedBus_.waitedCycles() - waitedBefore);
    clockedBus_.idle(cycles - static_cast<int>(passed));
}

void Console::runFrame() {
    clock_.startBatching();
    uint64_t finished = ppu_.finishedPictures();
    while (ppu_.finishedPictures() == finished) {
        step();
    }
    clock_.stopBatching();
}

const Frame& Console::frame() const { return ppu_.frame(); }

std::vector<float> Console::takeSamples() { return apu_.takeSamples(); }

int Console::handleInterrupt() {
    // NMI goes first if both arrive together. The IRQ is not lost: its line
    // stays on until the device that asked for it has been dealt with.
    if (!clock_.nmiJustArrived() && interrupts_.takeNmi()) {
        return cpu_.nmi();
    }
    if (!clock_.irqJustArrived() && interrupts_.irqRequested()) {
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

Apu& Console::apu() { return apu_; }

InterruptLines& Console::interrupts() { return interrupts_; }
