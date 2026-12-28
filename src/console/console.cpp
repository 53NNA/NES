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
      ioRegisters_(controller1_, controller2_, oamDma_),
      cpu_(bus_) {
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
    advance(cpu_.reset());
}

int Console::step() {
    int cycles = handleInterrupt();
    if (cycles == 0) {
        cycles = cpu_.step();
        if (oamDma_.pending()) {
            cycles += oamDma_.run(bus_, cpuCycles_ + cycles);
        }
    }
    advance(cycles);
    return cycles;
}

int Console::handleInterrupt() {
    // NMI goes first if both arrive together. The IRQ is not lost: its line
    // stays on until the device that asked for it has been dealt with.
    if (interrupts_.takeNmi()) {
        return cpu_.nmi();
    }
    if (interrupts_.irqRequested()) {
        return cpu_.irq();  // 0 if the program has turned IRQs off
    }
    return 0;
}

void Console::advance(int cycles) {
    cpuCycles_ += cycles;
    // The PPU (3 steps per CPU cycle) and the APU will catch up here.
}

uint64_t Console::cpuCycles() const { return cpuCycles_; }

Controller& Console::controller1() { return controller1_; }

Controller& Console::controller2() { return controller2_; }

Cpu& Console::cpu() { return cpu_; }

NesBus& Console::bus() { return bus_; }

MockPpu& Console::ppu() { return ppu_; }

InterruptLines& Console::interrupts() { return interrupts_; }
