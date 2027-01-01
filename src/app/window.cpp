#include "src/app/window.h"

#include <array>
#include <cstdint>

#include "src/ppu/colors.h"

namespace {

constexpr int kScale = 3;
#ifdef __ANDROID__
constexpr uint32_t kWindowFlags = SDL_WINDOW_FULLSCREEN_DESKTOP;
#else
constexpr uint32_t kWindowFlags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
#endif

void check(bool succeeded) {
    if (!succeeded) {
        throw WindowError(std::string("cannot open the window: ") + SDL_GetError());
    }
}

}  // namespace

Window::Window(const std::string& title) {
    try {
        open(title);
    } catch (const WindowError&) {
        close();  // C++ does not call the destructor if the constructor fails.
        throw;
    }
}

Window::~Window() { close(); }

void Window::open(const std::string& title) {
    check(SDL_Init(SDL_INIT_VIDEO) == 0);
    window_ = SDL_CreateWindow(title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               kFrameWidth * kScale, kFrameHeight * kScale, kWindowFlags);
    check(window_ != nullptr);
    renderer_ = SDL_CreateRenderer(window_, -1, 0);
    check(renderer_ != nullptr);

    // SDL stretches the picture to the window and keeps its proportions.
    check(SDL_RenderSetLogicalSize(renderer_, kFrameWidth, kFrameHeight) == 0);
    texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                 kFrameWidth, kFrameHeight);
    check(texture_ != nullptr);
}

void Window::close() {
    SDL_DestroyTexture(texture_);
    SDL_DestroyRenderer(renderer_);
    SDL_DestroyWindow(window_);
    SDL_Quit();
}

void Window::setTitle(const std::string& title) { SDL_SetWindowTitle(window_, title.c_str()); }

void Window::show(const Frame& frame) {
    // Convert the 64 NES colors once instead of repacking every pixel.
    static const auto palette = [] {
        std::array<uint32_t, 64> result{};
        for (unsigned i = 0; i < result.size(); ++i) {
            Rgb c = toRgb(i);
            result[i] = 0xFF000000u | c.red << 16 | c.green << 8 | c.blue;
        }
        return result;
    }();
    std::array<uint32_t, kFrameWidth * kFrameHeight> pixels;
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            pixels[y * kFrameWidth + x] = palette[frame.at(x, y) & 0x3F];
        }
    }
    SDL_UpdateTexture(texture_, nullptr, pixels.data(), kFrameWidth * sizeof(uint32_t));
    SDL_RenderClear(renderer_);
    SDL_RenderCopy(renderer_, texture_, nullptr, nullptr);
    SDL_RenderPresent(renderer_);
}
