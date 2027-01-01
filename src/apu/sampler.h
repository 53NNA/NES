#pragma once

#include <vector>

// How many numbers per second we give to the computer's speakers.
constexpr int kSampleRate = 48000;

// Turns the APU's output, which changes 1.8 million times per second, into the
// 48,000 samples per second that a computer plays.
class Sampler {
  public:
    // Every CPU cycle, with a level between 0 and 1.
    void add(float level);

    // The same as calling add() `cycles` times with this level.
    void addRepeated(float level, int cycles);

    // Returns the samples since the last call, between -1 and 1. If nobody takes
    // them for a second, the rest is thrown away.
    std::vector<float> take();

  private:
    void finishSample();
    float removeOffset(float level);

    std::vector<float> samples_;

    // The sample being made
    float sum_ = 0;
    int count_ = 0;
    int progress_ = 0;

    float lastIn_ = 0;
    float lastOut_ = 0;
};
