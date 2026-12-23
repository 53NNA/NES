#include "src/cpu/cpu.h"

namespace {

constexpr uint16_t kStackPage = 0x0100;

constexpr int kInterruptCycles = 7;

}  // namespace

Cpu::Cpu(Bus& bus) : bus_(bus) {}

int Cpu::reset() {
    // The chip reuses its interrupt circuitry for reset, but with writes turned
    // off. The stack pointer drops by 3 although nothing is saved. That is why
    // it is $FD after power-on: 0 - 3 wraps around to $FD.
    reg.sp -= 3;
    reg.setFlag(kInterruptDisable, true);
    reg.pc = readWord(bus_, kResetVector);
    jammed_ = false;
    return kInterruptCycles;
}

int Cpu::step() {
    if (jammed_) {
        return 1;  // Time still passes for the rest of the console.
    }

    // Fetch
    uint8_t opcodeByte = bus_.read(reg.pc);
    reg.pc++;

    // Decode
    const Opcode& opcode = decode(opcodeByte);
    Operand operand = resolveOperand(opcode.mode, reg, bus_);

    // Execute
    int cycles = opcode.cycles;
    if (opcode.pageCrossAddsCycle && operand.pageCrossed) {
        cycles++;
    }
    cycles += execute(opcode, operand);
    return cycles;
}

int Cpu::nmi() {
    if (jammed_) {
        return 0;
    }
    enterInterrupt(kNmiVector, false);
    return kInterruptCycles;
}

int Cpu::irq() {
    if (jammed_ || reg.flag(kInterruptDisable)) {
        return 0;
    }
    enterInterrupt(kIrqVector, false);
    return kInterruptCycles;
}

bool Cpu::jammed() const { return jammed_; }

void Cpu::enterInterrupt(uint16_t vector, bool breakFlag) {
    pushWord(reg.pc);
    pushStatus(breakFlag);
    // Set I after saving the flags, so RTI restores the old value.
    reg.setFlag(kInterruptDisable, true);
    reg.pc = readWord(bus_, vector);
}

// The stack grows downwards from $01FF. SP is 8 bits, so it wraps by itself and
// can never leave page 1.
void Cpu::push(uint8_t value) {
    bus_.write(kStackPage | reg.sp, value);
    reg.sp--;
}

uint8_t Cpu::pop() {
    reg.sp++;
    return bus_.read(kStackPage | reg.sp);
}

// High byte first, so the address ends up little-endian in memory.
void Cpu::pushWord(uint16_t value) {
    push(value >> 8);
    push(value & 0xFF);
}

uint16_t Cpu::popWord() {
    uint8_t low = pop();
    uint8_t high = pop();
    return (high << 8) | low;
}

// B is not stored in the CPU. It is only added to the pushed copy, so a handler
// can tell BRK (B = 1) from a hardware IRQ (B = 0).
void Cpu::pushStatus(bool breakFlag) {
    uint8_t status = reg.status | kUnused;
    if (breakFlag) {
        status |= kBreak;
    } else {
        status &= ~kBreak;
    }
    push(status);
}

void Cpu::popStatus() {
    reg.status = pop();
    reg.setFlag(kBreak, false);
    reg.setFlag(kUnused, true);
}
