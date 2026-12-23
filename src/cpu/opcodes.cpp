#include "src/cpu/opcodes.h"

#include <array>

namespace {

// One row per opcode byte, in order, so the byte itself is the index.
//
// Columns: instruction, addressing mode, cycles, page cross adds a cycle, official.
//
// Branches also take extra cycles, but only when taken, so the CPU adds those.
// Stores always pay for a possible page cross, so it is already in their count.
const std::array<Opcode, 256> kOpcodes = {{
    // $00-$0F
    {Instruction::BRK, AddressingMode::Implied, 7, false, true},      // $00
    {Instruction::ORA, AddressingMode::IndirectX, 6, false, true},    // $01
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},     // $02
    {Instruction::SLO, AddressingMode::IndirectX, 8, false, false},   // $03
    {Instruction::NOP, AddressingMode::ZeroPage, 3, false, false},    // $04
    {Instruction::ORA, AddressingMode::ZeroPage, 3, false, true},     // $05
    {Instruction::ASL, AddressingMode::ZeroPage, 5, false, true},     // $06
    {Instruction::SLO, AddressingMode::ZeroPage, 5, false, false},    // $07
    {Instruction::PHP, AddressingMode::Implied, 3, false, true},      // $08
    {Instruction::ORA, AddressingMode::Immediate, 2, false, true},    // $09
    {Instruction::ASL, AddressingMode::Accumulator, 2, false, true},  // $0A
    {Instruction::ANC, AddressingMode::Immediate, 2, false, false},   // $0B
    {Instruction::NOP, AddressingMode::Absolute, 4, false, false},    // $0C
    {Instruction::ORA, AddressingMode::Absolute, 4, false, true},     // $0D
    {Instruction::ASL, AddressingMode::Absolute, 6, false, true},     // $0E
    {Instruction::SLO, AddressingMode::Absolute, 6, false, false},    // $0F
    // $10-$1F
    {Instruction::BPL, AddressingMode::Relative, 2, false, true},    // $10
    {Instruction::ORA, AddressingMode::IndirectY, 5, true, true},    // $11
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},    // $12
    {Instruction::SLO, AddressingMode::IndirectY, 8, false, false},  // $13
    {Instruction::NOP, AddressingMode::ZeroPageX, 4, false, false},  // $14
    {Instruction::ORA, AddressingMode::ZeroPageX, 4, false, true},   // $15
    {Instruction::ASL, AddressingMode::ZeroPageX, 6, false, true},   // $16
    {Instruction::SLO, AddressingMode::ZeroPageX, 6, false, false},  // $17
    {Instruction::CLC, AddressingMode::Implied, 2, false, true},     // $18
    {Instruction::ORA, AddressingMode::AbsoluteY, 4, true, true},    // $19
    {Instruction::NOP, AddressingMode::Implied, 2, false, false},    // $1A
    {Instruction::SLO, AddressingMode::AbsoluteY, 7, false, false},  // $1B
    {Instruction::NOP, AddressingMode::AbsoluteX, 4, true, false},   // $1C
    {Instruction::ORA, AddressingMode::AbsoluteX, 4, true, true},    // $1D
    {Instruction::ASL, AddressingMode::AbsoluteX, 7, false, true},   // $1E
    {Instruction::SLO, AddressingMode::AbsoluteX, 7, false, false},  // $1F
    // $20-$2F
    {Instruction::JSR, AddressingMode::Absolute, 6, false, true},     // $20
    {Instruction::AND, AddressingMode::IndirectX, 6, false, true},    // $21
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},     // $22
    {Instruction::RLA, AddressingMode::IndirectX, 8, false, false},   // $23
    {Instruction::BIT, AddressingMode::ZeroPage, 3, false, true},     // $24
    {Instruction::AND, AddressingMode::ZeroPage, 3, false, true},     // $25
    {Instruction::ROL, AddressingMode::ZeroPage, 5, false, true},     // $26
    {Instruction::RLA, AddressingMode::ZeroPage, 5, false, false},    // $27
    {Instruction::PLP, AddressingMode::Implied, 4, false, true},      // $28
    {Instruction::AND, AddressingMode::Immediate, 2, false, true},    // $29
    {Instruction::ROL, AddressingMode::Accumulator, 2, false, true},  // $2A
    {Instruction::ANC, AddressingMode::Immediate, 2, false, false},   // $2B
    {Instruction::BIT, AddressingMode::Absolute, 4, false, true},     // $2C
    {Instruction::AND, AddressingMode::Absolute, 4, false, true},     // $2D
    {Instruction::ROL, AddressingMode::Absolute, 6, false, true},     // $2E
    {Instruction::RLA, AddressingMode::Absolute, 6, false, false},    // $2F
    // $30-$3F
    {Instruction::BMI, AddressingMode::Relative, 2, false, true},    // $30
    {Instruction::AND, AddressingMode::IndirectY, 5, true, true},    // $31
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},    // $32
    {Instruction::RLA, AddressingMode::IndirectY, 8, false, false},  // $33
    {Instruction::NOP, AddressingMode::ZeroPageX, 4, false, false},  // $34
    {Instruction::AND, AddressingMode::ZeroPageX, 4, false, true},   // $35
    {Instruction::ROL, AddressingMode::ZeroPageX, 6, false, true},   // $36
    {Instruction::RLA, AddressingMode::ZeroPageX, 6, false, false},  // $37
    {Instruction::SEC, AddressingMode::Implied, 2, false, true},     // $38
    {Instruction::AND, AddressingMode::AbsoluteY, 4, true, true},    // $39
    {Instruction::NOP, AddressingMode::Implied, 2, false, false},    // $3A
    {Instruction::RLA, AddressingMode::AbsoluteY, 7, false, false},  // $3B
    {Instruction::NOP, AddressingMode::AbsoluteX, 4, true, false},   // $3C
    {Instruction::AND, AddressingMode::AbsoluteX, 4, true, true},    // $3D
    {Instruction::ROL, AddressingMode::AbsoluteX, 7, false, true},   // $3E
    {Instruction::RLA, AddressingMode::AbsoluteX, 7, false, false},  // $3F
    // $40-$4F
    {Instruction::RTI, AddressingMode::Implied, 6, false, true},      // $40
    {Instruction::EOR, AddressingMode::IndirectX, 6, false, true},    // $41
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},     // $42
    {Instruction::SRE, AddressingMode::IndirectX, 8, false, false},   // $43
    {Instruction::NOP, AddressingMode::ZeroPage, 3, false, false},    // $44
    {Instruction::EOR, AddressingMode::ZeroPage, 3, false, true},     // $45
    {Instruction::LSR, AddressingMode::ZeroPage, 5, false, true},     // $46
    {Instruction::SRE, AddressingMode::ZeroPage, 5, false, false},    // $47
    {Instruction::PHA, AddressingMode::Implied, 3, false, true},      // $48
    {Instruction::EOR, AddressingMode::Immediate, 2, false, true},    // $49
    {Instruction::LSR, AddressingMode::Accumulator, 2, false, true},  // $4A
    {Instruction::ALR, AddressingMode::Immediate, 2, false, false},   // $4B
    {Instruction::JMP, AddressingMode::Absolute, 3, false, true},     // $4C
    {Instruction::EOR, AddressingMode::Absolute, 4, false, true},     // $4D
    {Instruction::LSR, AddressingMode::Absolute, 6, false, true},     // $4E
    {Instruction::SRE, AddressingMode::Absolute, 6, false, false},    // $4F
    // $50-$5F
    {Instruction::BVC, AddressingMode::Relative, 2, false, true},    // $50
    {Instruction::EOR, AddressingMode::IndirectY, 5, true, true},    // $51
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},    // $52
    {Instruction::SRE, AddressingMode::IndirectY, 8, false, false},  // $53
    {Instruction::NOP, AddressingMode::ZeroPageX, 4, false, false},  // $54
    {Instruction::EOR, AddressingMode::ZeroPageX, 4, false, true},   // $55
    {Instruction::LSR, AddressingMode::ZeroPageX, 6, false, true},   // $56
    {Instruction::SRE, AddressingMode::ZeroPageX, 6, false, false},  // $57
    {Instruction::CLI, AddressingMode::Implied, 2, false, true},     // $58
    {Instruction::EOR, AddressingMode::AbsoluteY, 4, true, true},    // $59
    {Instruction::NOP, AddressingMode::Implied, 2, false, false},    // $5A
    {Instruction::SRE, AddressingMode::AbsoluteY, 7, false, false},  // $5B
    {Instruction::NOP, AddressingMode::AbsoluteX, 4, true, false},   // $5C
    {Instruction::EOR, AddressingMode::AbsoluteX, 4, true, true},    // $5D
    {Instruction::LSR, AddressingMode::AbsoluteX, 7, false, true},   // $5E
    {Instruction::SRE, AddressingMode::AbsoluteX, 7, false, false},  // $5F
    // $60-$6F
    {Instruction::RTS, AddressingMode::Implied, 6, false, true},      // $60
    {Instruction::ADC, AddressingMode::IndirectX, 6, false, true},    // $61
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},     // $62
    {Instruction::RRA, AddressingMode::IndirectX, 8, false, false},   // $63
    {Instruction::NOP, AddressingMode::ZeroPage, 3, false, false},    // $64
    {Instruction::ADC, AddressingMode::ZeroPage, 3, false, true},     // $65
    {Instruction::ROR, AddressingMode::ZeroPage, 5, false, true},     // $66
    {Instruction::RRA, AddressingMode::ZeroPage, 5, false, false},    // $67
    {Instruction::PLA, AddressingMode::Implied, 4, false, true},      // $68
    {Instruction::ADC, AddressingMode::Immediate, 2, false, true},    // $69
    {Instruction::ROR, AddressingMode::Accumulator, 2, false, true},  // $6A
    {Instruction::ARR, AddressingMode::Immediate, 2, false, false},   // $6B
    {Instruction::JMP, AddressingMode::Indirect, 5, false, true},     // $6C
    {Instruction::ADC, AddressingMode::Absolute, 4, false, true},     // $6D
    {Instruction::ROR, AddressingMode::Absolute, 6, false, true},     // $6E
    {Instruction::RRA, AddressingMode::Absolute, 6, false, false},    // $6F
    // $70-$7F
    {Instruction::BVS, AddressingMode::Relative, 2, false, true},    // $70
    {Instruction::ADC, AddressingMode::IndirectY, 5, true, true},    // $71
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},    // $72
    {Instruction::RRA, AddressingMode::IndirectY, 8, false, false},  // $73
    {Instruction::NOP, AddressingMode::ZeroPageX, 4, false, false},  // $74
    {Instruction::ADC, AddressingMode::ZeroPageX, 4, false, true},   // $75
    {Instruction::ROR, AddressingMode::ZeroPageX, 6, false, true},   // $76
    {Instruction::RRA, AddressingMode::ZeroPageX, 6, false, false},  // $77
    {Instruction::SEI, AddressingMode::Implied, 2, false, true},     // $78
    {Instruction::ADC, AddressingMode::AbsoluteY, 4, true, true},    // $79
    {Instruction::NOP, AddressingMode::Implied, 2, false, false},    // $7A
    {Instruction::RRA, AddressingMode::AbsoluteY, 7, false, false},  // $7B
    {Instruction::NOP, AddressingMode::AbsoluteX, 4, true, false},   // $7C
    {Instruction::ADC, AddressingMode::AbsoluteX, 4, true, true},    // $7D
    {Instruction::ROR, AddressingMode::AbsoluteX, 7, false, true},   // $7E
    {Instruction::RRA, AddressingMode::AbsoluteX, 7, false, false},  // $7F
    // $80-$8F
    {Instruction::NOP, AddressingMode::Immediate, 2, false, false},  // $80
    {Instruction::STA, AddressingMode::IndirectX, 6, false, true},   // $81
    {Instruction::NOP, AddressingMode::Immediate, 2, false, false},  // $82
    {Instruction::SAX, AddressingMode::IndirectX, 6, false, false},  // $83
    {Instruction::STY, AddressingMode::ZeroPage, 3, false, true},    // $84
    {Instruction::STA, AddressingMode::ZeroPage, 3, false, true},    // $85
    {Instruction::STX, AddressingMode::ZeroPage, 3, false, true},    // $86
    {Instruction::SAX, AddressingMode::ZeroPage, 3, false, false},   // $87
    {Instruction::DEY, AddressingMode::Implied, 2, false, true},     // $88
    {Instruction::NOP, AddressingMode::Immediate, 2, false, false},  // $89
    {Instruction::TXA, AddressingMode::Implied, 2, false, true},     // $8A
    {Instruction::XAA, AddressingMode::Immediate, 2, false, false},  // $8B
    {Instruction::STY, AddressingMode::Absolute, 4, false, true},    // $8C
    {Instruction::STA, AddressingMode::Absolute, 4, false, true},    // $8D
    {Instruction::STX, AddressingMode::Absolute, 4, false, true},    // $8E
    {Instruction::SAX, AddressingMode::Absolute, 4, false, false},   // $8F
    // $90-$9F
    {Instruction::BCC, AddressingMode::Relative, 2, false, true},    // $90
    {Instruction::STA, AddressingMode::IndirectY, 6, false, true},   // $91
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},    // $92
    {Instruction::SHA, AddressingMode::IndirectY, 6, false, false},  // $93
    {Instruction::STY, AddressingMode::ZeroPageX, 4, false, true},   // $94
    {Instruction::STA, AddressingMode::ZeroPageX, 4, false, true},   // $95
    {Instruction::STX, AddressingMode::ZeroPageY, 4, false, true},   // $96
    {Instruction::SAX, AddressingMode::ZeroPageY, 4, false, false},  // $97
    {Instruction::TYA, AddressingMode::Implied, 2, false, true},     // $98
    {Instruction::STA, AddressingMode::AbsoluteY, 5, false, true},   // $99
    {Instruction::TXS, AddressingMode::Implied, 2, false, true},     // $9A
    {Instruction::TAS, AddressingMode::AbsoluteY, 5, false, false},  // $9B
    {Instruction::SHY, AddressingMode::AbsoluteX, 5, false, false},  // $9C
    {Instruction::STA, AddressingMode::AbsoluteX, 5, false, true},   // $9D
    {Instruction::SHX, AddressingMode::AbsoluteY, 5, false, false},  // $9E
    {Instruction::SHA, AddressingMode::AbsoluteY, 5, false, false},  // $9F
    // $A0-$AF
    {Instruction::LDY, AddressingMode::Immediate, 2, false, true},   // $A0
    {Instruction::LDA, AddressingMode::IndirectX, 6, false, true},   // $A1
    {Instruction::LDX, AddressingMode::Immediate, 2, false, true},   // $A2
    {Instruction::LAX, AddressingMode::IndirectX, 6, false, false},  // $A3
    {Instruction::LDY, AddressingMode::ZeroPage, 3, false, true},    // $A4
    {Instruction::LDA, AddressingMode::ZeroPage, 3, false, true},    // $A5
    {Instruction::LDX, AddressingMode::ZeroPage, 3, false, true},    // $A6
    {Instruction::LAX, AddressingMode::ZeroPage, 3, false, false},   // $A7
    {Instruction::TAY, AddressingMode::Implied, 2, false, true},     // $A8
    {Instruction::LDA, AddressingMode::Immediate, 2, false, true},   // $A9
    {Instruction::TAX, AddressingMode::Implied, 2, false, true},     // $AA
    {Instruction::LXA, AddressingMode::Immediate, 2, false, false},  // $AB
    {Instruction::LDY, AddressingMode::Absolute, 4, false, true},    // $AC
    {Instruction::LDA, AddressingMode::Absolute, 4, false, true},    // $AD
    {Instruction::LDX, AddressingMode::Absolute, 4, false, true},    // $AE
    {Instruction::LAX, AddressingMode::Absolute, 4, false, false},   // $AF
    // $B0-$BF
    {Instruction::BCS, AddressingMode::Relative, 2, false, true},    // $B0
    {Instruction::LDA, AddressingMode::IndirectY, 5, true, true},    // $B1
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},    // $B2
    {Instruction::LAX, AddressingMode::IndirectY, 5, true, false},   // $B3
    {Instruction::LDY, AddressingMode::ZeroPageX, 4, false, true},   // $B4
    {Instruction::LDA, AddressingMode::ZeroPageX, 4, false, true},   // $B5
    {Instruction::LDX, AddressingMode::ZeroPageY, 4, false, true},   // $B6
    {Instruction::LAX, AddressingMode::ZeroPageY, 4, false, false},  // $B7
    {Instruction::CLV, AddressingMode::Implied, 2, false, true},     // $B8
    {Instruction::LDA, AddressingMode::AbsoluteY, 4, true, true},    // $B9
    {Instruction::TSX, AddressingMode::Implied, 2, false, true},     // $BA
    {Instruction::LAS, AddressingMode::AbsoluteY, 4, true, false},   // $BB
    {Instruction::LDY, AddressingMode::AbsoluteX, 4, true, true},    // $BC
    {Instruction::LDA, AddressingMode::AbsoluteX, 4, true, true},    // $BD
    {Instruction::LDX, AddressingMode::AbsoluteY, 4, true, true},    // $BE
    {Instruction::LAX, AddressingMode::AbsoluteY, 4, true, false},   // $BF
    // $C0-$CF
    {Instruction::CPY, AddressingMode::Immediate, 2, false, true},   // $C0
    {Instruction::CMP, AddressingMode::IndirectX, 6, false, true},   // $C1
    {Instruction::NOP, AddressingMode::Immediate, 2, false, false},  // $C2
    {Instruction::DCP, AddressingMode::IndirectX, 8, false, false},  // $C3
    {Instruction::CPY, AddressingMode::ZeroPage, 3, false, true},    // $C4
    {Instruction::CMP, AddressingMode::ZeroPage, 3, false, true},    // $C5
    {Instruction::DEC, AddressingMode::ZeroPage, 5, false, true},    // $C6
    {Instruction::DCP, AddressingMode::ZeroPage, 5, false, false},   // $C7
    {Instruction::INY, AddressingMode::Implied, 2, false, true},     // $C8
    {Instruction::CMP, AddressingMode::Immediate, 2, false, true},   // $C9
    {Instruction::DEX, AddressingMode::Implied, 2, false, true},     // $CA
    {Instruction::SBX, AddressingMode::Immediate, 2, false, false},  // $CB
    {Instruction::CPY, AddressingMode::Absolute, 4, false, true},    // $CC
    {Instruction::CMP, AddressingMode::Absolute, 4, false, true},    // $CD
    {Instruction::DEC, AddressingMode::Absolute, 6, false, true},    // $CE
    {Instruction::DCP, AddressingMode::Absolute, 6, false, false},   // $CF
    // $D0-$DF
    {Instruction::BNE, AddressingMode::Relative, 2, false, true},    // $D0
    {Instruction::CMP, AddressingMode::IndirectY, 5, true, true},    // $D1
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},    // $D2
    {Instruction::DCP, AddressingMode::IndirectY, 8, false, false},  // $D3
    {Instruction::NOP, AddressingMode::ZeroPageX, 4, false, false},  // $D4
    {Instruction::CMP, AddressingMode::ZeroPageX, 4, false, true},   // $D5
    {Instruction::DEC, AddressingMode::ZeroPageX, 6, false, true},   // $D6
    {Instruction::DCP, AddressingMode::ZeroPageX, 6, false, false},  // $D7
    {Instruction::CLD, AddressingMode::Implied, 2, false, true},     // $D8
    {Instruction::CMP, AddressingMode::AbsoluteY, 4, true, true},    // $D9
    {Instruction::NOP, AddressingMode::Implied, 2, false, false},    // $DA
    {Instruction::DCP, AddressingMode::AbsoluteY, 7, false, false},  // $DB
    {Instruction::NOP, AddressingMode::AbsoluteX, 4, true, false},   // $DC
    {Instruction::CMP, AddressingMode::AbsoluteX, 4, true, true},    // $DD
    {Instruction::DEC, AddressingMode::AbsoluteX, 7, false, true},   // $DE
    {Instruction::DCP, AddressingMode::AbsoluteX, 7, false, false},  // $DF
    // $E0-$EF
    {Instruction::CPX, AddressingMode::Immediate, 2, false, true},   // $E0
    {Instruction::SBC, AddressingMode::IndirectX, 6, false, true},   // $E1
    {Instruction::NOP, AddressingMode::Immediate, 2, false, false},  // $E2
    {Instruction::ISC, AddressingMode::IndirectX, 8, false, false},  // $E3
    {Instruction::CPX, AddressingMode::ZeroPage, 3, false, true},    // $E4
    {Instruction::SBC, AddressingMode::ZeroPage, 3, false, true},    // $E5
    {Instruction::INC, AddressingMode::ZeroPage, 5, false, true},    // $E6
    {Instruction::ISC, AddressingMode::ZeroPage, 5, false, false},   // $E7
    {Instruction::INX, AddressingMode::Implied, 2, false, true},     // $E8
    {Instruction::SBC, AddressingMode::Immediate, 2, false, true},   // $E9
    {Instruction::NOP, AddressingMode::Implied, 2, false, true},     // $EA
    {Instruction::SBC, AddressingMode::Immediate, 2, false, false},  // $EB
    {Instruction::CPX, AddressingMode::Absolute, 4, false, true},    // $EC
    {Instruction::SBC, AddressingMode::Absolute, 4, false, true},    // $ED
    {Instruction::INC, AddressingMode::Absolute, 6, false, true},    // $EE
    {Instruction::ISC, AddressingMode::Absolute, 6, false, false},   // $EF
    // $F0-$FF
    {Instruction::BEQ, AddressingMode::Relative, 2, false, true},    // $F0
    {Instruction::SBC, AddressingMode::IndirectY, 5, true, true},    // $F1
    {Instruction::JAM, AddressingMode::Implied, 2, false, false},    // $F2
    {Instruction::ISC, AddressingMode::IndirectY, 8, false, false},  // $F3
    {Instruction::NOP, AddressingMode::ZeroPageX, 4, false, false},  // $F4
    {Instruction::SBC, AddressingMode::ZeroPageX, 4, false, true},   // $F5
    {Instruction::INC, AddressingMode::ZeroPageX, 6, false, true},   // $F6
    {Instruction::ISC, AddressingMode::ZeroPageX, 6, false, false},  // $F7
    {Instruction::SED, AddressingMode::Implied, 2, false, true},     // $F8
    {Instruction::SBC, AddressingMode::AbsoluteY, 4, true, true},    // $F9
    {Instruction::NOP, AddressingMode::Implied, 2, false, false},    // $FA
    {Instruction::ISC, AddressingMode::AbsoluteY, 7, false, false},  // $FB
    {Instruction::NOP, AddressingMode::AbsoluteX, 4, true, false},   // $FC
    {Instruction::SBC, AddressingMode::AbsoluteX, 4, true, true},    // $FD
    {Instruction::INC, AddressingMode::AbsoluteX, 7, false, true},   // $FE
    {Instruction::ISC, AddressingMode::AbsoluteX, 7, false, false},  // $FF
}};

}  // namespace

const Opcode& decode(uint8_t opcode) { return kOpcodes[opcode]; }
