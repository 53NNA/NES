#include "src/cpu/registers.h"

bool Registers::flag(Flag flag) const { return (status & flag) != 0; }

void Registers::setFlag(Flag flag, bool on) {
    if (on) {
        status |= flag;
    } else {
        status &= ~flag;
    }
}

void Registers::setZeroAndNegative(uint8_t result) {
    setFlag(kZero, result == 0);
    setFlag(kNegative, (result & 0x80) != 0);
}
