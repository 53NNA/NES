// Android equivalent of src/app/main.cpp. App owns the splash, menu and game loop.
#include <android/log.h>

#include <exception>
#include <memory>

#include "buttons.h"
#include "src/app/app.h"

extern "C" __attribute__((visibility("default"))) int SDL_main(int argc, char** argv) {
    if (argc != 3) {
        __android_log_print(ANDROID_LOG_ERROR, "Menu53", "Expected ROM and save folders");
        return 1;
    }
    try {
        auto app = std::make_unique<App>(argv[1], argv[2]);
        __android_log_print(ANDROID_LOG_INFO, "Menu53", "Opened menu. ROM directory: %s", argv[1]);
        ConsoleButtons buttons;
        app->run();
        return 0;
    } catch (const std::exception& e) {
        __android_log_print(ANDROID_LOG_ERROR, "Menu53", "Startup failed: %s", e.what());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "53NNES", e.what(), nullptr);
        return 1;
    }
}
