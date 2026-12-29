#include "src/app/speaker.h"

#include <iostream>

#include "src/apu/sampler.h"

namespace {

// We get the samples for one picture at a time. If a picture is a little late, the
// queue must not run empty, because that makes a crackling noise. But the longer
// the queue, the later you hear what you see.
constexpr int kStartSamples = kSampleRate / 20;  // 50 milliseconds
constexpr int kMostSamples = kSampleRate / 7;    // about 140 milliseconds

}  // namespace

Speaker::Speaker() {
    SDL_AudioSpec wanted{};
    wanted.freq = kSampleRate;
    wanted.format = AUDIO_F32SYS;
    wanted.channels = 1;
    wanted.samples = 512;  // how many it takes from the queue at a time

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) == 0) {
        device_ = SDL_OpenAudioDevice(nullptr, 0, &wanted, nullptr, 0);
    }
    if (device_ == 0) {
        std::cerr << "There will be no sound: " << SDL_GetError() << std::endl;
        return;
    }
    SDL_PauseAudioDevice(device_, 0);  // It starts out paused.
}

Speaker::~Speaker() {
    if (device_ != 0) {
        SDL_CloseAudioDevice(device_);
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void Speaker::play(const std::vector<float>& samples) {
    if (device_ == 0) {
        return;
    }
    // The clocks of the game and the sound card are never exactly the same, so
    // the queue slowly gets longer or shorter. Correct that when it gets too far.
    int queued = queuedSamples();
    if (queued > kMostSamples) {
        return;
    }
    if (queued == 0) {
        queue(std::vector<float>(kStartSamples, 0.0f));
    }
    queue(samples);
}

int Speaker::queuedSamples() const {
    return static_cast<int>(SDL_GetQueuedAudioSize(device_) / sizeof(float));
}

void Speaker::queue(const std::vector<float>& samples) {
    SDL_QueueAudio(device_, samples.data(), static_cast<uint32_t>(samples.size() * sizeof(float)));
}
