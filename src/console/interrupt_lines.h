#pragma once

#include <cstdint>

// The hardware that can request an IRQ. Each value is its own bit.
enum class IrqSource : uint8_t {
    ApuFrameCounter = 1 << 0,
    ApuSamples = 1 << 1,
    Mapper = 1 << 2,
};

// The two wires that other hardware uses to interrupt the CPU.
//
// They work differently:
//   NMI reacts to the wire being switched on. Leaving it on does nothing more.
//   IRQ reacts for as long as the wire is on. Several devices share this wire,
//   and it stays on until all of them have let go.
class InterruptLines {
  public:
    // The PPU turns this on at the start of vertical blank and off later.
    void setNmi(bool on);

    void setIrq(IrqSource source, bool on);

    // Sample all three devices together at the end of a CPU cycle.
    void sampleIrqs(bool frame, bool samples, bool mapper);

    // Is there an NMI that has not been taken yet?
    bool nmiPending() const { return nmiPending_; }

    // Was NMI switched on since the last call? Each switch-on counts once.
    bool takeNmi() {
        bool wasPending = nmiPending_;
        nmiPending_ = false;
        return wasPending;
    }

    // Is any device requesting an IRQ right now?
    bool irqRequested() const { return irqSources_ != 0; }

  private:
    bool nmiOn_ = false;
    bool nmiPending_ = false;
    uint8_t irqSources_ = 0;
};
