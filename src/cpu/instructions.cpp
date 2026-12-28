// What each instruction does. By the time we get here the opcode is decoded and
// the operand's address is known, so most instructions take only a line or two.

#include "src/cpu/alu.h"
#include "src/cpu/cpu.h"

int Cpu::execute(const Opcode& opcode, Operand operand) {
    uint16_t address = operand.address;

    switch (opcode.instruction) {
        // ----- Load and store -----
        case Instruction::LDA:
            loadA(bus_.read(address));
            break;
        case Instruction::LDX:
            reg.x = bus_.read(address);
            reg.setZeroAndNegative(reg.x);
            break;
        case Instruction::LDY:
            reg.y = bus_.read(address);
            reg.setZeroAndNegative(reg.y);
            break;
        case Instruction::STA:
            bus_.write(address, reg.a);
            break;
        case Instruction::STX:
            bus_.write(address, reg.x);
            break;
        case Instruction::STY:
            bus_.write(address, reg.y);
            break;

        // ----- Copy between registers -----
        case Instruction::TAX:
            reg.x = reg.a;
            reg.setZeroAndNegative(reg.x);
            break;
        case Instruction::TAY:
            reg.y = reg.a;
            reg.setZeroAndNegative(reg.y);
            break;
        case Instruction::TXA:
            loadA(reg.x);
            break;
        case Instruction::TYA:
            loadA(reg.y);
            break;
        case Instruction::TSX:
            reg.x = reg.sp;
            reg.setZeroAndNegative(reg.x);
            break;
        case Instruction::TXS:
            reg.sp = reg.x;  // The only copy that leaves the flags alone.
            break;

        // ----- Stack -----
        case Instruction::PHA:
            push(reg.a);
            break;
        case Instruction::PHP:
            pushStatus(true);
            break;
        case Instruction::PLA:
            loadA(pop());
            break;
        case Instruction::PLP:
            popStatus();
            break;

        // ----- Logic -----
        case Instruction::AND:
            loadA(reg.a & bus_.read(address));
            break;
        case Instruction::ORA:
            loadA(reg.a | bus_.read(address));
            break;
        case Instruction::EOR:
            loadA(reg.a ^ bus_.read(address));
            break;
        case Instruction::BIT: {
            // Z tests A against the value, but N and V are copied straight from it.
            uint8_t value = bus_.read(address);
            reg.setFlag(kZero, (reg.a & value) == 0);
            reg.setFlag(kNegative, (value & 0x80) != 0);
            reg.setFlag(kOverflow, (value & 0x40) != 0);
            break;
        }

        // ----- Arithmetic -----
        case Instruction::ADC:
            addToA(bus_.read(address));
            break;
        case Instruction::SBC:
            subtractFromA(bus_.read(address));
            break;
        case Instruction::CMP:
            compare(reg.a, bus_.read(address));
            break;
        case Instruction::CPX:
            compare(reg.x, bus_.read(address));
            break;
        case Instruction::CPY:
            compare(reg.y, bus_.read(address));
            break;

        // ----- Add or subtract one -----
        case Instruction::INC: {
            uint8_t value = readTarget(opcode, operand) + 1;
            writeTarget(opcode, operand, value);
            reg.setZeroAndNegative(value);
            break;
        }
        case Instruction::DEC: {
            uint8_t value = readTarget(opcode, operand) - 1;
            writeTarget(opcode, operand, value);
            reg.setZeroAndNegative(value);
            break;
        }
        case Instruction::INX:
            reg.x++;
            reg.setZeroAndNegative(reg.x);
            break;
        case Instruction::INY:
            reg.y++;
            reg.setZeroAndNegative(reg.y);
            break;
        case Instruction::DEX:
            reg.x--;
            reg.setZeroAndNegative(reg.x);
            break;
        case Instruction::DEY:
            reg.y--;
            reg.setZeroAndNegative(reg.y);
            break;

        // ----- Shift and rotate -----
        case Instruction::ASL:
            writeTarget(opcode, operand, shiftLeft(readTarget(opcode, operand)));
            break;
        case Instruction::LSR:
            writeTarget(opcode, operand, shiftRight(readTarget(opcode, operand)));
            break;
        case Instruction::ROL:
            writeTarget(opcode, operand, rotateLeft(readTarget(opcode, operand)));
            break;
        case Instruction::ROR:
            writeTarget(opcode, operand, rotateRight(readTarget(opcode, operand)));
            break;

        // ----- Jumps and subroutines -----
        case Instruction::JMP:
            reg.pc = address;
            break;
        case Instruction::JSR:
            // The chip saves the address of JSR's last byte, not of the next
            // instruction. RTS makes up for it by adding 1.
            pushWord(reg.pc - 1);
            reg.pc = address;
            break;
        case Instruction::RTS:
            reg.pc = popWord() + 1;
            break;

        // ----- Branches -----
        case Instruction::BCC:
            return branchIf(!reg.flag(kCarry), operand);
        case Instruction::BCS:
            return branchIf(reg.flag(kCarry), operand);
        case Instruction::BNE:
            return branchIf(!reg.flag(kZero), operand);
        case Instruction::BEQ:
            return branchIf(reg.flag(kZero), operand);
        case Instruction::BPL:
            return branchIf(!reg.flag(kNegative), operand);
        case Instruction::BMI:
            return branchIf(reg.flag(kNegative), operand);
        case Instruction::BVC:
            return branchIf(!reg.flag(kOverflow), operand);
        case Instruction::BVS:
            return branchIf(reg.flag(kOverflow), operand);

        // ----- Set and clear flags -----
        case Instruction::CLC:
            reg.setFlag(kCarry, false);
            break;
        case Instruction::CLD:
            reg.setFlag(kDecimal, false);
            break;
        case Instruction::CLI:
            reg.setFlag(kInterruptDisable, false);
            break;
        case Instruction::CLV:
            reg.setFlag(kOverflow, false);
            break;
        case Instruction::SEC:
            reg.setFlag(kCarry, true);
            break;
        case Instruction::SED:
            reg.setFlag(kDecimal, true);
            break;
        case Instruction::SEI:
            reg.setFlag(kInterruptDisable, true);
            break;

        // ----- System -----
        case Instruction::BRK:
            // An interrupt started by the program itself. The byte after BRK is
            // skipped: the saved return address is two past the opcode.
            reg.pc++;
            enterInterrupt(kIrqVector, true);
            break;
        case Instruction::RTI:
            popStatus();
            reg.pc = popWord();  // Unlike RTS, this is the exact address.
            break;
        case Instruction::NOP:
            // Undocumented NOPs with an address still read it. Reading can have
            // side effects on other chips, so do the read and drop the value.
            if (opcode.mode != AddressingMode::Implied) {
                bus_.read(address);
            }
            break;

        // ----- Undocumented: two instructions in one -----
        // Nobody designed these. The opcode bits happen to switch on the
        // circuits of two instructions at the same time.
        case Instruction::SLO: {  // ASL + ORA
            uint8_t value = shiftLeft(bus_.read(address));
            bus_.write(address, value);
            loadA(reg.a | value);
            break;
        }
        case Instruction::RLA: {  // ROL + AND
            uint8_t value = rotateLeft(bus_.read(address));
            bus_.write(address, value);
            loadA(reg.a & value);
            break;
        }
        case Instruction::SRE: {  // LSR + EOR
            uint8_t value = shiftRight(bus_.read(address));
            bus_.write(address, value);
            loadA(reg.a ^ value);
            break;
        }
        case Instruction::RRA: {  // ROR + ADC, using the carry from the ROR
            uint8_t value = rotateRight(bus_.read(address));
            bus_.write(address, value);
            addToA(value);
            break;
        }
        case Instruction::DCP: {  // DEC + CMP
            uint8_t value = bus_.read(address) - 1;
            bus_.write(address, value);
            compare(reg.a, value);
            break;
        }
        case Instruction::ISC: {  // INC + SBC
            uint8_t value = bus_.read(address) + 1;
            bus_.write(address, value);
            subtractFromA(value);
            break;
        }

        // ----- Undocumented: load and store combinations -----
        case Instruction::LAX:  // LDA + LDX
            loadA(bus_.read(address));
            reg.x = reg.a;
            break;
        case Instruction::SAX:  // Stores A AND X; no flags change
            bus_.write(address, reg.a & reg.x);
            break;
        case Instruction::LAS:
            reg.sp &= bus_.read(address);
            reg.x = reg.sp;
            loadA(reg.sp);
            break;

        // ----- Undocumented: immediate operand only -----
        case Instruction::ANC:  // AND, then copy N into C
            loadA(reg.a & bus_.read(address));
            reg.setFlag(kCarry, reg.flag(kNegative));
            break;
        case Instruction::ALR:  // AND + LSR A
            reg.a = shiftRight(reg.a & bus_.read(address));
            break;
        case Instruction::ARR:  // AND + ROR A, but C and V come from bits 6 and 5
            reg.a = rotateRight(reg.a & bus_.read(address));
            reg.setFlag(kCarry, (reg.a & 0x40) != 0);
            reg.setFlag(kOverflow, (((reg.a >> 6) ^ (reg.a >> 5)) & 1) != 0);
            break;
        case Instruction::SBX: {  // X = (A AND X) - value, with flags like CMP
            uint8_t left = reg.a & reg.x;
            uint8_t value = bus_.read(address);
            compare(left, value);
            reg.x = left - value;
            break;
        }

        // ----- Undocumented: unreliable on real chips -----
        // The results depend on the individual chip and even its temperature.
        // Emulators agree on $EE as a typical value for XAA's unpredictable bits.
        case Instruction::XAA:
            loadA((reg.a | 0xEE) & reg.x & bus_.read(address));
            break;
        case Instruction::LXA:
            // Other 6502 chips mix in some bits of A here. The NES has been seen
            // not to, and the test ROM instr_test-v5 expects that.
            loadA(bus_.read(address));
            reg.x = reg.a;
            break;
        case Instruction::SHA:
            storeWithHighByte(operand, reg.a & reg.x);
            break;
        case Instruction::SHX:
            storeWithHighByte(operand, reg.x);
            break;
        case Instruction::SHY:
            storeWithHighByte(operand, reg.y);
            break;
        case Instruction::TAS:
            reg.sp = reg.a & reg.x;
            storeWithHighByte(operand, reg.sp);
            break;

        case Instruction::JAM:
            jammed_ = true;
            break;
    }
    return 0;
}

// Returns the extra cycles: 1 for a taken branch, 2 if it lands on another page.
int Cpu::branchIf(bool condition, Operand target) {
    if (!condition) {
        return 0;
    }
    reg.pc = target.address;
    return target.pageCrossed ? 2 : 1;
}

uint8_t Cpu::readTarget(const Opcode& opcode, Operand operand) {
    if (opcode.mode == AddressingMode::Accumulator) {
        return reg.a;
    }
    return bus_.read(operand.address);
}

void Cpu::writeTarget(const Opcode& opcode, Operand operand, uint8_t value) {
    if (opcode.mode == AddressingMode::Accumulator) {
        reg.a = value;
    } else {
        bus_.write(operand.address, value);
    }
}

void Cpu::loadA(uint8_t value) {
    reg.a = value;
    reg.setZeroAndNegative(value);
}

void Cpu::addToA(uint8_t value) {
    alu::AddResult result = alu::add(reg.a, value, reg.flag(kCarry));
    reg.setFlag(kCarry, result.carry);
    reg.setFlag(kOverflow, result.overflow);
    loadA(result.value);
}

void Cpu::subtractFromA(uint8_t value) {
    alu::AddResult result = alu::subtract(reg.a, value, reg.flag(kCarry));
    reg.setFlag(kCarry, result.carry);
    reg.setFlag(kOverflow, result.overflow);
    loadA(result.value);
}

void Cpu::compare(uint8_t registerValue, uint8_t value) {
    alu::CompareResult result = alu::compare(registerValue, value);
    reg.setFlag(kCarry, result.carry);
    reg.setZeroAndNegative(result.difference);
}

uint8_t Cpu::shiftLeft(uint8_t value) {
    alu::ShiftResult result = alu::shiftLeft(value);
    reg.setFlag(kCarry, result.carry);
    reg.setZeroAndNegative(result.value);
    return result.value;
}

uint8_t Cpu::shiftRight(uint8_t value) {
    alu::ShiftResult result = alu::shiftRight(value);
    reg.setFlag(kCarry, result.carry);
    reg.setZeroAndNegative(result.value);
    return result.value;
}

uint8_t Cpu::rotateLeft(uint8_t value) {
    alu::ShiftResult result = alu::rotateLeft(value, reg.flag(kCarry));
    reg.setFlag(kCarry, result.carry);
    reg.setZeroAndNegative(result.value);
    return result.value;
}

uint8_t Cpu::rotateRight(uint8_t value) {
    alu::ShiftResult result = alu::rotateRight(value, reg.flag(kCarry));
    reg.setFlag(kCarry, result.carry);
    reg.setZeroAndNegative(result.value);
    return result.value;
}

// SHA, SHX, SHY and TAS store `value` ANDed with the high byte of the address
// plus one. The chip is computing that high byte in case the index crosses a
// page, and it leaks into the data. If a page really is crossed, the leaked
// result even replaces the high byte of the address.
void Cpu::storeWithHighByte(Operand operand, uint8_t value) {
    uint8_t highPlusOne = operand.address >> 8;
    if (!operand.pageCrossed) {
        highPlusOne++;  // After a page cross the address already includes the + 1.
    }
    uint8_t stored = value & highPlusOne;
    uint16_t address = operand.address;
    if (operand.pageCrossed) {
        address = (stored << 8) | (address & 0xFF);
    }
    bus_.write(address, stored);
}
