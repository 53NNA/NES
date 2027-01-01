#include "src/apu/apu.h"

#include <algorithm>

#include "src/apu/mixer.h"

namespace {

constexpr uint16_t kPulse1 = 0x4000;
constexpr uint16_t kPulse2 = 0x4004;
constexpr uint16_t kTriangle = 0x4008;
constexpr uint16_t kNoise = 0x400C;
constexpr uint16_t kDmc = 0x4010;
constexpr uint16_t kAfterDmc = 0x4014;
constexpr uint16_t kStatus = 0x4015;
constexpr uint16_t kFrameCounter = 0x4017;

}  // namespace

void Apu::reset() {
    writeStatus(0);
    frameCounter_.reset();
}

void Apu::tick() {
    oddCycle_ = !oddCycle_;

    FrameClocks clocks = frameCounter_.tick();
    if (clocks.quarter) {
        pulse1_.clockEnvelope();
        pulse2_.clockEnvelope();
        triangle_.clockLinearCounter();
        noise_.clockEnvelope();
    }
    if (clocks.half) {
        pulse1_.clockLengthAndSweep();
        pulse2_.clockLengthAndSweep();
        triangle_.clockLength();
        noise_.clockLength();
    }
    // Only register writes and half-frame clocks can change a pending count.
    // Apply them together so a simultaneous decrement still takes priority.
    if (pendingLengthWrites_ || clocks.half) {
        pulse1_.length().applyWrites();
        pulse2_.length().applyWrites();
        triangle_.length().applyWrites();
        noise_.length().applyWrites();
        pendingLengthWrites_ = false;
    }

    if (oddCycle_) {
        pulse1_.tick();
        pulse2_.tick();
    }
    triangle_.tick();
    noise_.tick();
    dmc_.tick();

    sampler_.add(level());
}

float Apu::level() const {
    return mix(pulse1_.output(), pulse2_.output(), triangle_.output(), noise_.output(),
               dmc_.output());
}

void Apu::run(int cycles) {
    while (cycles > 0) {
        int quiet = std::min(cycles, quietCycles());
        if (quiet > 0) {
            skipQuiet(quiet);
            cycles -= quiet;
        } else {
            tick();
            cycles--;
        }
    }
}

int Apu::quietCycles() const {
    if (pendingLengthWrites_) {
        return 0;
    }
    // The pulse channels only run in every second cycle. If the last one was odd, the
    // next one is free.
    int pulses = std::min(pulse1_.quietTicks(), pulse2_.quietTicks());
    int cycles = 2 * pulses + (oddCycle_ ? 1 : 0);
    cycles = std::min(cycles, triangle_.quietTicks());
    cycles = std::min(cycles, noise_.quietTicks());
    cycles = std::min(cycles, dmc_.quietTicks());
    return std::min(cycles, frameCounter_.quietTicks());
}

void Apu::skipQuiet(int cycles) {
    sampler_.addRepeated(level(), cycles);

    int pulseTicks = (cycles + (oddCycle_ ? 0 : 1)) / 2;
    pulse1_.skip(pulseTicks);
    pulse2_.skip(pulseTicks);
    triangle_.skip(cycles);
    noise_.skip(cycles);
    dmc_.skip(cycles);
    frameCounter_.skip(cycles);
    if (cycles % 2 == 1) {
        oddCycle_ = !oddCycle_;
    }
}

int Apu::cyclesUntilEvent() const {
    return std::min(frameCounter_.cyclesUntilIrq(), dmc_.cyclesUntilByteNeeded());
}

uint8_t Apu::read(uint16_t address) { return address == kStatus ? readStatus() : 0; }

void Apu::write(uint16_t address, uint8_t value) {
    pendingLengthWrites_ = true;
    int number = address % 4;
    if (address == kStatus) {
        writeStatus(value);
    } else if (address == kFrameCounter) {
        frameCounter_.write(value, oddCycle_);
    } else if (address < kPulse1 || address >= kAfterDmc) {
        return;
    } else if (address >= kDmc) {
        dmc_.write(number, value);
    } else if (address >= kNoise) {
        noise_.write(number, value);
    } else if (address >= kTriangle) {
        triangle_.write(number, value);
    } else if (address >= kPulse2) {
        pulse2_.write(number, value);
    } else {
        pulse1_.write(number, value);
    }
}

// ---D NT21: one bit for each channel
void Apu::writeStatus(uint8_t value) {
    pulse1_.length().setEnabled((value & 0x01) != 0);
    pulse2_.length().setEnabled((value & 0x02) != 0);
    triangle_.length().setEnabled((value & 0x04) != 0);
    noise_.length().setEnabled((value & 0x08) != 0);
    dmc_.clearIrq();
    dmc_.setEnabled((value & 0x10) != 0, oddCycle_);
}

// IF-D NT21: the two interrupts, and one bit for each channel that is playing
uint8_t Apu::readStatus() {
    uint8_t status = 0;
    status |= pulse1_.length().active() ? 0x01 : 0;
    status |= pulse2_.length().active() ? 0x02 : 0;
    status |= triangle_.length().active() ? 0x04 : 0;
    status |= noise_.length().active() ? 0x08 : 0;
    status |= dmc_.active() ? 0x10 : 0;
    status |= frameCounter_.irqRequested() ? 0x40 : 0;
    status |= dmc_.irqRequested() ? 0x80 : 0;
    frameCounter_.clearIrq();
    return status;
}

bool Apu::frameIrqRequested() const { return frameCounter_.irqRequested(); }

bool Apu::dmcIrqRequested() const { return dmc_.irqRequested(); }

Dmc& Apu::dmc() { return dmc_; }

std::vector<float> Apu::takeSamples() { return sampler_.take(); }
