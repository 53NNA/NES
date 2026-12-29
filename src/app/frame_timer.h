#pragma once

#include <chrono>

// Keeps the game at the speed of a real NES: about 60 pictures per second.
class FrameTimer {
  public:
    FrameTimer();

    // Waits until it is time for the next picture.
    void wait();

  private:
    std::chrono::steady_clock::time_point next_;
};
