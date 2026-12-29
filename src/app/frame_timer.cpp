#include "src/app/frame_timer.h"

#include <thread>

namespace {

using Clock = std::chrono::steady_clock;

// An NES draws 60.0988 pictures per second, so each takes 16.639 milliseconds.
constexpr std::chrono::nanoseconds kFrameTime{16639267};

}  // namespace

FrameTimer::FrameTimer() : next_(Clock::now() + kFrameTime) {}

void FrameTimer::wait() {
    Clock::time_point now = Clock::now();
    if (now > next_ + 10 * kFrameTime) {
        // Far behind, for example because the computer was asleep. Go on from
        // here instead of rushing to catch up.
        next_ = now;
    }
    std::this_thread::sleep_until(next_);
    next_ += kFrameTime;
}
