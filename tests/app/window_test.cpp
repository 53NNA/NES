// Reads back what the window shows. SDL's "dummy" driver stands in for a screen.

#include "src/app/window.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "src/ppu/colors.h"

namespace {

// All the pixels in the only window, as 0xAARRGGBB.
std::vector<uint32_t> readPixels(int width, int height) {
    std::vector<uint32_t> pixels(width * height);
    SDL_Renderer* renderer = SDL_GetRenderer(SDL_GetWindowFromID(1));
    SDL_Rect everything{0, 0, width, height};
    EXPECT_EQ(SDL_RenderReadPixels(renderer, &everything, SDL_PIXELFORMAT_ARGB8888, pixels.data(),
                                   width * sizeof(uint32_t)),
              0)
        << SDL_GetError();
    return pixels;
}

}  // namespace

TEST(Window, TitleCanChange) {
    Window window("before");
    EXPECT_STREQ(SDL_GetWindowTitle(SDL_GetWindowFromID(1)), "before");
    window.setTitle("after");
    EXPECT_STREQ(SDL_GetWindowTitle(SDL_GetWindowFromID(1)), "after");
}

TEST(Window, ShowsEveryPixelThreeTimesAsLarge) {
    Frame frame;
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            frame.set(x, y, (x * 7 + y * 13) % 64);
        }
    }
    Window window("test");
    window.show(frame);

    constexpr int kWidth = kFrameWidth * 3;
    constexpr int kHeight = kFrameHeight * 3;
    std::vector<uint32_t> pixels = readPixels(kWidth, kHeight);
    for (int y = 0; y < kHeight; y++) {
        for (int x = 0; x < kWidth; x++) {
            Rgb color = toRgb(frame.at(x / 3, y / 3));
            uint32_t expected = color.red << 16 | color.green << 8 | color.blue;
            ASSERT_EQ(pixels[y * kWidth + x] & 0xFFFFFF, expected) << x << ", " << y;
        }
    }
}
