#include "src/apu/sampler.h"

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
