#pragma once

#include <cstdint>

#include "src/cpu/addressing.h"
#include "src/cpu/opcodes.h"
#include "src/cpu/registers.h"
#include "src/memory/bus.h"

// Fixed places in memory that hold the address of each handler.
constexpr uint16_t kNmiVector = 0xFFFA;
constexpr uint16_t kResetVector = 0xFFFC;
constexpr uint16_t kIrqVector = 0xFFFE;  // BRK uses this one too

// The NES CPU: a 6502 without decimal mode.
//
// Call reset() once, then step() repeatedly. Every function that takes time
// returns how many clock cycles it used, so other hardware can keep pace.
class Cpu {
  public:
    explicit Cpu(Bus& bus);

    // Like pressing the reset button: starts running at the address stored in
    // $FFFC-$FFFD.
    int reset();

    // Runs one whole instruction.
    int step();

    // Interrupts pause the program and run a handler. Call these between steps.
    // They return 0 if the CPU did not respond.
    int nmi();  // Cannot be ignored. Handler address is stored at $FFFA-$FFFB.
    int irq();  // Ignored while the I flag is set. Handler address is at $FFFE-$FFFF.

    // True after a JAM opcode. Only reset() gets the CPU going again.
    bool jammed() const;

    // Public so tests and debugging tools can inspect and change them.
    Registers reg;

  private:
    // Carries out one instruction and returns any extra cycles a branch used.
    // This is in instructions.cpp; everything else is in cpu.cpp.
    int execute(const Opcode& opcode, Operand operand);

    int branchIf(bool condition, Operand target);

    // Shifts and INC/DEC change a value in place, either in A or in memory.
    uint8_t readTarget(const Opcode& opcode, Operand operand);
    void writeTarget(const Opcode& opcode, Operand operand, uint8_t value);

    // Operations on A that several instructions share.
    void loadA(uint8_t value);
    void addToA(uint8_t value);
    void subtractFromA(uint8_t value);
    void compare(uint8_t registerValue, uint8_t value);

    // Shifts return the new value and set C, Z and N.
    uint8_t shiftLeft(uint8_t value);
    uint8_t shiftRight(uint8_t value);
    uint8_t rotateLeft(uint8_t value);
    uint8_t rotateRight(uint8_t value);

    void storeWithHighByte(Operand operand, uint8_t value);

    void push(uint8_t value);
    uint8_t pop();
    void pushWord(uint16_t value);
    uint16_t popWord();
    void pushStatus(bool breakFlag);
    void popStatus();

    // Saves PC and the flags, then jumps to the address stored at `vector`.
    void enterInterrupt(uint16_t vector, bool breakFlag);

    Bus& bus_;
    bool jammed_ = false;
};
