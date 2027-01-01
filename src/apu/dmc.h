#pragma once

#include <cstdint>

// The DMC (delta modulation channel): plays recorded sounds from the cartridge,
// such as drums or voices.
//
// Each bit of a recording moves the output up or down a little. The DMC cannot
// read memory by itself. It says which byte it needs, and somebody else has to
// pause the CPU, read it and pass it in.
class Dmc {
  public:
    // `number` is 0-3, for $4010-$4013.
    void write(int number, uint8_t value);

    // From $4015. Switching it on starts the recording, unless it is playing.
    // The APU runs at half the speed of the CPU, so the exact start depends on
    // whether the CPU's cycle is odd.
    void setEnabled(bool enabled, bool oddCycle);

    // Every CPU cycle.
    void tick();

    // For how many ticks will the output not change? skip() does that many at once.
    int quietTicks() const;
    void skip(int ticks);

    // For how many cycles is it certain that needsByte() stays false?
    int cyclesUntilByteNeeded() const;

    // Asked before every read of the CPU. Most of the time no recording is playing.
    bool needsByte() const { return bytesLeft_ > 0 && !hasNextByte_ && startDelay_ == 0; }
    uint16_t byteAddress() const;
    void giveByte(uint8_t value);

    // Is there more of the recording to read?
    bool active() const;

    // The DMC can interrupt the CPU at the end of a recording.
    bool irqRequested() const;
    void clearIrq();

    int output() const;  // 0-127

  private:
    void start();
    void playBit();

    // Settings
    bool irqEnabled_ = false;
    bool loop_ = false;
    int period_ = 428;
    uint16_t startAddress_ = 0xC000;
    int length_ = 1;

    // Reading
    uint16_t address_ = 0xC000;
    int bytesLeft_ = 0;
    int startDelay_ = 0;
    uint8_t nextByte_ = 0;
    bool hasNextByte_ = false;
    bool irq_ = false;

    // Playing
    int timer_ = 1;  // bits change in even cycles
    uint8_t bits_ = 0;
    int bitsLeft_ = 8;
    bool silent_ = true;
    int level_ = 0;
};
