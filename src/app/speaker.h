#pragma once

#include <SDL.h>

#include <vector>

// Plays the sound of the NES, made with SDL. If the computer has no working sound
// device, it prints a warning and stays silent, so the game can still be played.
class Speaker {
  public:
    Speaker();
    ~Speaker();

    // There is only one, and it must be closed exactly once.
    Speaker(const Speaker&) = delete;
    Speaker& operator=(const Speaker&) = delete;

    // Adds these samples to the queue. SDL plays the queue in the background.
    void play(const std::vector<float>& samples);

    // How many samples are waiting to be played.
    int queuedSamples() const;

  private:
    void queue(const std::vector<float>& samples);

    SDL_AudioDeviceID device_ = 0;  // 0 if there is none
};
