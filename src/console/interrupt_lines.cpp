#include "src/console/interrupt_lines.h"

void InterruptLines::setNmi(bool on) {
    if (on && !nmiOn_) {
        nmiPending_ = true;
    }
    nmiOn_ = on;
}

void InterruptLines::setIrq(IrqSource source, bool on) {
    uint8_t bit = static_cast<uint8_t>(source);
    if (on) {
        irqSources_ |= bit;
    } else {
        irqSources_ &= ~bit;
    }
}

void InterruptLines::sampleIrqs(bool frame, bool samples, bool mapper) {
    constexpr uint8_t kSampled = static_cast<uint8_t>(IrqSource::ApuFrameCounter) |
                                 static_cast<uint8_t>(IrqSource::ApuSamples) |
                                 static_cast<uint8_t>(IrqSource::Mapper);
    irqSources_ = (irqSources_ & ~kSampled) |  // Leave any other device alone.
                  (frame ? static_cast<uint8_t>(IrqSource::ApuFrameCounter) : 0) |
                  (samples ? static_cast<uint8_t>(IrqSource::ApuSamples) : 0) |
                  (mapper ? static_cast<uint8_t>(IrqSource::Mapper) : 0);
}
