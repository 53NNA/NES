#include "src/apu/sampler.h"

#include <algorithm>

namespace {

constexpr int kCpuCyclesPerSecond = 1789773;

// Lets everything above about 90 Hz through, like the circuit in an NES.
constexpr float kKeep = 0.9884f;

}  // namespace

void Sampler::add(float level) {
    // Each sample is the average of about 37 cycles. Only taking every 37th level
    // would add false notes, because it misses what happens in between.
    sum_ += level;
    count_++;

    // 1789773 / 48000 is not a whole number, so some samples take a cycle more.
    progress_ += kSampleRate;
    if (progress_ < kCpuCyclesPerSecond) {
        return;
    }
    finishSample();
}

void Sampler::addRepeated(float level, int cycles) {
    while (cycles > 0) {
        // How many cycles are left until this sample is complete? (Rounded up)
        int needed = (kCpuCyclesPerSecond - progress_ + kSampleRate - 1) / kSampleRate;
        int now = std::min(cycles, needed);
        // Multiplying would be faster, but it rounds differently.
        for (int i = 0; i < now; i++) {
            sum_ += level;
        }
        count_ += now;
        progress_ += now * kSampleRate;
        cycles -= now;
        if (now == needed) {
            finishSample();
        }
    }
}

void Sampler::finishSample() {
    progress_ -= kCpuCyclesPerSecond;
    float sample = removeOffset(sum_ / count_);
    sum_ = 0;
    count_ = 0;
    if (samples_.size() < kSampleRate) {
        samples_.push_back(sample);
    }
}

std::vector<float> Sampler::take() {
    std::vector<float> result;
    result.swap(samples_);
    return result;
}

// The mixer's level is never negative, but a speaker should rest in the middle.
// This slowly pulls the sound towards 0 without changing the notes.
float Sampler::removeOffset(float level) {
    lastOut_ = kKeep * (lastOut_ + level - lastIn_);
    lastIn_ = level;
    return lastOut_;
}
