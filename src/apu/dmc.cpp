#include "src/apu/dmc.h"

#include <algorithm>

namespace {

constexpr int kForever = 1 << 20;

// CPU cycles for each bit
constexpr int kPeriods[16] = {428, 380, 340, 320, 286, 254, 226, 214,
                              190, 160, 142, 128, 106, 84,  72,  54};

constexpr int kHighestLevel = 127;

}  // namespace

void Dmc::write(int number, uint8_t value) {
    switch (number) {
        case 0:
            irqEnabled_ = (value & 0x80) != 0;
            loop_ = (value & 0x40) != 0;
            period_ = kPeriods[value & 0x0F];
            if (!irqEnabled_) {
                irq_ = false;
            }
            break;
        case 1:
            level_ = value & 0x7F;
            break;
        case 2:
            startAddress_ = 0xC000 + value * 64;
            break;
        case 3:
            length_ = value * 16 + 1;
            break;
    }
}

void Dmc::setEnabled(bool enabled, bool oddCycle) {
    if (!enabled) {
        bytesLeft_ = 0;
    } else if (bytesLeft_ == 0) {
        start();
        startDelay_ = oddCycle ? 2 : 3;  // The chip needs a moment.
    }
}

void Dmc::start() {
    address_ = startAddress_;
    bytesLeft_ = length_;
}

void Dmc::tick() {
    if (startDelay_ > 0) {
        startDelay_--;
    }
    if (timer_ > 0) {
        timer_--;
    } else {
        timer_ = period_ - 1;
        playBit();
    }
}

void Dmc::playBit() {
    if (!silent_) {
        int change = (bits_ & 1) != 0 ? 2 : -2;
        if (level_ + change >= 0 && level_ + change <= kHighestLevel) {
            level_ += change;
        }
        bits_ >>= 1;
    }

    bitsLeft_--;
    if (bitsLeft_ == 0) {
        bitsLeft_ = 8;
        silent_ = !hasNextByte_;
        bits_ = nextByte_;
        hasNextByte_ = false;
    }
}

int Dmc::quietTicks() const { return timer_; }

void Dmc::skip(int ticks) {
    startDelay_ = std::max(startDelay_ - ticks, 0);
    timer_ -= ticks;
}

int Dmc::cyclesUntilByteNeeded() const {
    if (bytesLeft_ == 0) {
        return kForever;
    }
    if (!hasNextByte_) {
        return startDelay_;
    }
    // The next byte moves on when the last bit of this one has been played.
    return timer_ + 1 + (bitsLeft_ - 1) * period_;
}

uint16_t Dmc::byteAddress() const { return address_; }

void Dmc::giveByte(uint8_t value) {
    nextByte_ = value;
    hasNextByte_ = true;

    // Recordings are in $8000-$FFFF, so go back to the start of that.
    address_ = address_ == 0xFFFF ? 0x8000 : address_ + 1;
    bytesLeft_--;
    if (bytesLeft_ == 0) {
        if (loop_) {
            start();
        } else if (irqEnabled_) {
            irq_ = true;
        }
    }
}

bool Dmc::active() const { return bytesLeft_ > 0; }

bool Dmc::irqRequested() const { return irq_; }

void Dmc::clearIrq() { irq_ = false; }

int Dmc::output() const { return level_; }
