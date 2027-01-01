// Physical button sysfs input reader for this DragonBoard 410c Android image.
// Test first. --play and --unplug create a virtual keyboard. Never drive GPIO outputs.
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>

using Clock = std::chrono::steady_clock;
volatile sig_atomic_t stopNow = 0;
void stop(int) { stopNow = 1; }
[[noreturn]] void fail(std::string what) {
    int e = errno;
    throw std::runtime_error(what + " (" + std::strerror(e) + ")");
}
void put(int fd, const void* data, size_t n) {
    if (write(fd, data, n) != static_cast<ssize_t>(n)) fail("write");
}
void setFile(const std::string& path, const std::string& value) {
    int fd = open(path.c_str(), O_WRONLY | O_CLOEXEC);
    if (fd < 0) fail(path);
    auto n = write(fd, value.c_str(), value.size());
    int error = errno;
    close(fd);
    if (n != static_cast<ssize_t>(value.size())) {
        errno = error;
        fail(path + " " + value);
    }
}
std::string readFile(const std::string& path) {
    int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) fail(path);
    char data[128];
    auto n = read(fd, data, sizeof(data));
    int e = errno;
    close(fd);
    if (n <= 0) {
        errno = e;
        fail(path);
    }
    return std::string(data, n);
}
struct Pin {
    int number, key;
    const char* title;
    int fd = -1;
    bool owned = false, raw = false, held = false;
    Clock::time_point changed{};
    void setup() {
        std::string id = std::to_string(number), path = "gpio" + id + "/";
        setFile("export", id);  // Fail if already claimed. Never release a foreign pin.
        owned = true;
        setFile(path + "direction", "in");
        fd = open((path + "value").c_str(), O_RDONLY | O_CLOEXEC);
        if (fd < 0) fail(path);
    }
    bool update() {
        char c;
        if (lseek(fd, 0, SEEK_SET) < 0 || read(fd, &c, 1) != 1) fail(title);
        if (c != '0' && c != '1') throw std::runtime_error("Unexpected GPIO level");
        auto now = Clock::now();
        if (raw != (c == '0')) {
            raw = c == '0';
            changed = now;
        }
        if (raw == held || now - changed < std::chrono::milliseconds(5)) return false;
        held = raw;
        return true;
    }
    ~Pin() {
        if (fd >= 0) close(fd);
        if (owned) try {
                setFile("unexport", std::to_string(number));
            } catch (const std::exception& ex) {
                std::fprintf(stderr, "%s\n", ex.what());
            }
    }
};
struct Keyboard {
    int fd = -1;
    bool created = false;
    void create(const Pin* keys, size_t count) {
        fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) fail("/dev/uinput");
        if (ioctl(fd, UI_SET_EVBIT, EV_KEY) < 0) fail("EV_KEY");
        for (size_t i = 0; i < count; i++)
            if (ioctl(fd, UI_SET_KEYBIT, keys[i].key) < 0) fail("key bit");
        uinput_user_dev info{};
        std::snprintf(info.name, sizeof(info.name), "Dragon NES buttons");
        info.id.bustype = BUS_VIRTUAL;
        info.id.version = 1;
        put(fd, &info, sizeof(info));
        if (ioctl(fd, UI_DEV_CREATE) < 0) fail("create keyboard");
        created = true;
        usleep(600000);
    }
    void send(int code, bool down) {
        input_event event{};
        event.type = EV_KEY;
        event.code = code;
        event.value = down;
        put(fd, &event, sizeof(event));
        input_event sync{};
        sync.type = EV_SYN;
        sync.code = SYN_REPORT;
        put(fd, &sync, sizeof(sync));
    }
    ~Keyboard() {
        if (created) ioctl(fd, UI_DEV_DESTROY);
        if (fd >= 0) close(fd);
    }
};
// Disconnect only after all eight pins and the virtual keyboard are ready.
// No system files are changed. The reader ends on SIGTERM or reboot.
void releaseTerminal() {
    int ready[2];
    if (pipe(ready) < 0) fail("pipe");
    pid_t pid = fork();
    if (pid < 0) fail("fork");
    if (pid > 0) {
        close(ready[1]);
        char ack = 0;
        if (read(ready[0], &ack, 1) != 1 || ack != 'Y') {
            std::fprintf(stderr, "Button reader could not detach.\n");
            _exit(1);
        }
        // The child now owns these pins and the keyboard. Do not run destructors here.
        std::printf("Buttons ready for unplugging. PID %d. Reboot to stop.\n", int(pid));
        std::fflush(stdout);
        _exit(0);
    }
    close(ready[0]);
    if (setsid() < 0) fail("setsid");
    int sink = open("/dev/null", O_RDWR);
    if (sink < 0) fail("/dev/null");
    for (int i = 0; i < 3; ++i) {
        if (dup2(sink, i) < 0) fail("dup2");
    }
    if (sink > 2) close(sink);
    put(ready[1], "Y", 1);
    close(ready[1]);
}
int main(int argc, char** argv) {
    bool unplug = argc == 2 && !std::strcmp(argv[1], "--unplug");
    bool play = unplug || (argc == 2 && !std::strcmp(argv[1], "--play"));
    bool one = argc == 2 && !std::strcmp(argv[1], "--test-a");
    if (!play && !one && !(argc == 2 && !std::strcmp(argv[1], "--test"))) {
        std::fprintf(stderr, "Usage: padinput --test-a | --test | --play | --unplug\n");
        return 2;
    }
    for (int s : {SIGINT, SIGTERM, SIGHUP, SIGPIPE}) signal(s, stop);
    try {
        if (chdir("/sys/class/gpio") < 0) fail("GPIO sysfs");
        if (std::stoi(readFile("gpiochip902/ngpio")) != 122 ||
            readFile("gpiochip902/label").find("msm_tlmm_gpio") == std::string::npos)
            throw std::runtime_error("Unexpected controller. Check pin mapping.");
        Pin keys[] = {{926, KEY_X, "A"},         {930, KEY_Z, "B"},
                      {938, KEY_UP, "Up"},       {914, KEY_DOWN, "Down"},
                      {915, KEY_LEFT, "Left"},   {971, KEY_RIGHT, "Right"},
                      {937, KEY_ENTER, "Start"}, {936, KEY_RIGHTSHIFT, "Select"}};
        size_t count = one ? 1 : sizeof(keys) / sizeof(keys[0]);
        Keyboard keyboard;
        for (size_t i = 0; i < count; i++) keys[i].setup();
        if (unplug) {
            for (size_t i = 0; i < count; ++i) {
                auto& pin = keys[i];
                pin.update();
                if (pin.raw) {
                    throw std::runtime_error(
                        std::string(pin.title) +
                        " reads pressed. Release all buttons and check the pull-ups first.");
                }
            }
        }
        if (play) keyboard.create(keys, count);
        if (unplug) releaseTerminal();
        std::puts(play ? "Keyboard active"
                       : "Reading levels only. Press and release each wired button.");
        std::fflush(stdout);
        while (!stopNow) {
            for (size_t i = 0; i < count; i++) {
                auto& k = keys[i];
                if (k.update()) {
                    if (play) keyboard.send(k.key, k.held);
                    std::printf("%s %s\n", k.title, k.held ? "down" : "up");
                    std::fflush(stdout);
                }
            }
            usleep(2000);
        }
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "%s\n", ex.what());
        return 1;
    }
}
