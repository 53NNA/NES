#pragma once

#include <cstdint>

// What the other parts of the APU should do in this cycle.
struct FrameClocks {
    bool quarter = false;  // envelopes and the triangle's linear counter
    bool half = false;     // length counters and sweeps
};

// The APU's metronome. It tells the other parts when to change their volume,
// length and pitch.
//
// It repeats a pattern of 4 or 5 steps. With 4 steps it can also interrupt the
// CPU at the end, 60 times per second.
class FrameCounter {
  public:
    // From $4017:
    //   MI-- ----   M: 5 steps instead of 4   I: no interrupts
    //
    // The pattern starts again a few cycles later. The APU runs at half the speed
    // of the CPU, so how many depends on whether the CPU's cycle is odd.
    void write(uint8_t value, bool oddCycle);

    // Starts the pattern again right away, with the same settings.
    void reset();

    // Every CPU cycle.
    FrameClocks tick();

    // For how many ticks will nothing happen? skip() does that many at once.
    int quietTicks() const;
    void skip(int ticks);

    // For how many cycles is it certain that no new interrupt is requested?
    int cyclesUntilIrq() const;

    bool irqRequested() const;
    void clearIrq();

  private:
    bool fiveSteps_ = false;
    bool irqDisabled_ = false;
    bool irq_ = false;
    int cycle_ = 0;
    int restartDelay_ = 0;
};
