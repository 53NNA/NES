#pragma once

#include <SDL.h>
#include <android/log.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

// The boot setup exports only these inputs. The app can read their levels,
// but cannot drive pins, change permissions or inject keys into other apps.
class ConsoleButtons {
    using Time = std::chrono::steady_clock;
    struct Button {
        int gpio;
        SDL_Keycode key;
        int fd = -1;
        bool raw = false;
        bool down = false;
        bool armed = false;
        Time::time_point since{};

        bool connect() {
            char path[96];
            std::snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", gpio);
            fd = open(path, O_RDONLY | O_CLOEXEC);
            if (fd < 0) return false;
            // Legacy --play also exports pins. Only read pins assigned by our
            // boot setup, or we could deliver both SDL and virtual key events.
            struct stat info{};
            return fstat(fd, &info) == 0 && info.st_gid == getgid() &&
                   (info.st_mode & 0777) == 0440;
        }
        bool send(bool pressed) {
            SDL_Event event{};
            event.type = pressed ? SDL_KEYDOWN : SDL_KEYUP;
            event.key.state = pressed ? 1 : 0;
            event.key.keysym.sym = key;
            if (SDL_PushEvent(&event) != 1) return false;
            down = pressed;
            return true;
        }
        bool sample(Time::time_point now) {
            char value;
            if (lseek(fd, 0, SEEK_SET) < 0 || read(fd, &value, 1) != 1 ||
                (value != '0' && value != '1'))
                return false;
            bool pressed = value == '0';
            if (since == Time::time_point{} || pressed != raw) {
                raw = pressed;
                since = now;
            }
            if (now - since < std::chrono::milliseconds(5)) return true;
            // Ignore a button held through power-on until it is released.
            if (!raw) armed = true;
            if (armed && down != raw) send(raw);
            return true;
        }
        void disconnect() {
            if (fd >= 0) close(fd);
            fd = -1;
            if (down) send(false);
            armed = false;
            since = {};
        }
    };
    Button keys_[8] = {{926, SDLK_x},    {930, SDLK_z},     {938, SDLK_UP},     {914, SDLK_DOWN},
                       {915, SDLK_LEFT}, {971, SDLK_RIGHT}, {937, SDLK_RETURN}, {936, SDLK_RSHIFT}};
    std::atomic<bool> stop_{false};
    std::thread reader_;

    void run() {
        bool warned = false;
        while (!stop_) {
            bool ready = true;
            for (auto& key : keys_) {
                if (!key.connect()) {
                    ready = false;
                    if (!warned) {
                        __android_log_print(ANDROID_LOG_INFO, "NESpad", "Waiting for GPIO %d",
                                            key.gpio);
                        warned = true;
                    }
                    break;
                }
            }
            if (ready) {
                bool announced = false;
                warned = false;
                while (!stop_ && ready) {
                    auto now = Time::now();
                    for (auto& key : keys_) {
                        if (!key.sample(now)) {
                            ready = false;
                            break;
                        }
                    }
                    if (!ready) {
                        __android_log_print(ANDROID_LOG_ERROR, "NESpad", "Input read failed");
                    } else if (!announced) {
                        __android_log_print(ANDROID_LOG_INFO, "NESpad", "8 inputs ready");
                        announced = true;
                    }
                    usleep(3000);
                }
            }
            for (auto& key : keys_) key.disconnect();
            // The post-boot script may run after the Android activity opens.
            for (int i = 0; i < 10 && !stop_; ++i) usleep(50000);
        }
    }

  public:
    ConsoleButtons() : reader_([this] { run(); }) {}
    ~ConsoleButtons() {
        stop_ = true;
        reader_.join();
    }
};
