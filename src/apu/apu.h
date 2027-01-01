#pragma once

#include <cstdint>
#include <vector>

#include "src/apu/dmc.h"
#include "src/apu/frame_counter.h"
#include "src/apu/noise.h"
#include "src/apu/pulse.h"
#include "src/apu/sampler.h"
#include "src/apu/triangle.h"
#include "src/memory/bus.h"

// The sound chip (audio processing unit). It has 5 channels that play at the
// same time:
//
//   $4000-$4003  pulse 1
//   $4004-$4007  pulse 2
//   $4008-$400B  triangle
//   $400C-$400F  noise
//   $4010-$4013  DMC (recorded sounds)
//   $4015        write: switch channels on or off, read: what is playing
//   $4017        write: frame counter
class Apu : public Bus {
  public:
    // Like the reset button: silences all channels.
    void reset();

    // Runs for one CPU cycle.
    void tick();

    // Only $4015 can be read. Reading it also clears the frame counter's
    // interrupt.
    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

    bool frameIrqRequested() const;
    bool dmcIrqRequested() const;

    // The DMC needs somebody to read memory for it.
    Dmc& dmc();

    // The sound since the last call, kSampleRate samples per second.
    std::vector<float> takeSamples();

  private:
    void writeStatus(uint8_t value);
    uint8_t readStatus();

    Pulse pulse1_{true};
    Pulse pulse2_{false};
    Triangle triangle_;
    Noise noise_;
    Dmc dmc_;
    FrameCounter frameCounter_;
    Sampler sampler_;

    bool pendingLengthWrites_ = false;
    bool oddCycle_ = false;
};
