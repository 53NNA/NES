#include "src/ppu/ppu_timing.h"

namespace {

constexpr int kLastChanceToSkip = 337;

}  // namespace

void PpuTiming::advance(bool drawing) {
    // The chip leaves out one of the last dots of the preparation line. It decides
    // a little before the end, so switching drawing on later than that is too late.
    bool isOddFrame = frame_ % 2 == 1;
    if (isOddFrame && drawing && isAt(kLastLine, kLastChanceToSkip)) {
        dot_++;
    }

    dot_++;
    if (dot_ == kDotsPerLine) {
        dot_ = 0;
        scanline_++;
        if (scanline_ == kLinesPerFrame) {
            startNextFrame();
        }
    }
}

void PpuTiming::startNextFrame() {
    dot_ = 0;
    scanline_ = 0;
    frame_++;
}

uint64_t PpuTiming::frame() const { return frame_; }
