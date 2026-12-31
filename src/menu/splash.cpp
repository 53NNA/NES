#include "src/menu/splash.h"

#include <algorithm>
#include <cstdlib>
#include <string>

#include "src/menu/text.h"

namespace {

// When things happen, in pictures since the start
constexpr int kCartridgeIsIn = 45;
constexpr int kPowerLeavesSlot = 55;
constexpr int kTitleAppears = 125;
constexpr int kEnd = 270;

// NES color numbers
constexpr uint8_t kBoard = 0x0A;  // dark green
constexpr uint8_t kWireOff = 0x1A;
constexpr uint8_t kWireOn = 0x38;  // yellow
constexpr uint8_t kBlack = 0x0F;
constexpr uint8_t kDarkGray = 0x00;
constexpr uint8_t kGray = 0x10;
constexpr uint8_t kWhite = 0x30;
constexpr uint8_t kRed = 0x16;

// Where things are, in pixels
constexpr int kMiddle = kFrameWidth / 2;
constexpr int kChipTop = 100;
constexpr int kChipWidth = 56;
constexpr int kChipHeight = 32;
constexpr int kBusTop = 156;  // the wires that go from side to side
constexpr int kSlotTop = 180;
constexpr int kSlotHeight = 10;
constexpr int kWires = 4;
constexpr int kWireSpacing = 4;

struct Chip {
    const char* name;
    int middle;
};

constexpr Chip kChips[] = {{"CPU", 48}, {"PPU", kMiddle}, {"RAM", 208}};

void drawBox(Frame& frame, int left, int top, int width, int height, uint8_t color) {
    for (int y = std::max(top, 0); y < std::min(top + height, kFrameHeight); y++) {
        for (int x = std::max(left, 0); x < std::min(left + width, kFrameWidth); x++) {
            frame.set(x, y, color);
        }
    }
}

void drawCentered(Frame& frame, int middle, int y, const std::string& text, uint8_t color,
                  int scale = 1) {
    // The last column of a letter's square is empty, and so are the two before it.
    int width = (static_cast<int>(text.size()) * kLetterSize - 3) * scale;
    drawText(frame, middle - width / 2, y, text, color, scale);
}

// How far the power has come from the slot, in pixels along the wires.
int powerDistance(int time) { return std::max(0, time - kPowerLeavesSlot) * 3; }

// How long the wires from the slot to a chip are.
int wireLength(const Chip& chip) {
    return (kSlotTop - kBusTop) + std::abs(chip.middle - kMiddle) +
           (kBusTop - kChipTop - kChipHeight);
}

// Draws the wires to one chip: up from the slot, to the side, and up to the chip.
// The first `powered` pixels are lit.
void drawWires(Frame& frame, const Chip& chip, int powered) {
    int direction = chip.middle > kMiddle ? 1 : -1;
    int sideways = std::abs(chip.middle - kMiddle);
    for (int wire = 0; wire < kWires; wire++) {
        int shift = wire * kWireSpacing - (kWires - 1) * kWireSpacing / 2;
        // Turning the order around keeps the wires on the left from crossing.
        int busY = kBusTop + shift * direction;
        int x = kMiddle + shift;
        int y = kSlotTop;
        for (int step = 0; step < wireLength(chip); step++) {
            frame.set(x, y, step < powered ? kWireOn : kWireOff);
            if (x == kMiddle + shift && y > busY) {
                y--;
            } else if (x != chip.middle + shift && sideways > 0) {
                x += direction;
            } else if (y > kChipTop + kChipHeight) {
                y--;
            }
        }
    }
}

void drawChip(Frame& frame, const Chip& chip, bool powered) {
    int left = chip.middle - kChipWidth / 2;
    for (int pin = 0; pin < 7; pin++) {
        int x = left + 3 + pin * 8;
        drawBox(frame, x, kChipTop - 4, 3, kChipHeight + 8, kGray);
    }
    drawBox(frame, left, kChipTop, kChipWidth, kChipHeight, kBlack);
    drawBox(frame, left, kChipTop + kChipHeight / 2 - 3, 3, 6, kDarkGray);  // the notch
    drawCentered(frame, chip.middle, kChipTop + 8, chip.name, powered ? kWhite : kDarkGray);
    drawBox(frame, chip.middle - 2, kChipTop + 21, 4, 4, powered ? kRed : kDarkGray);
}

void drawCartridge(Frame& frame, int time) {
    // It starts below the picture and stops with its top inside the slot.
    int remaining = std::max(0, kCartridgeIsIn - time);
    int top = kSlotTop + kSlotHeight / 2 + remaining * 2;
    drawBox(frame, kMiddle - 36, top, 72, 80, kGray);
    drawBox(frame, kMiddle - 36, top, 4, 80, kWhite);
    drawBox(frame, kMiddle + 32, top, 4, 80, kDarkGray);
    drawBox(frame, kMiddle - 24, top + 16, 48, 40, kRed);
    drawCentered(frame, kMiddle, top + 24, "GAME", kWhite);
}

void drawSlot(Frame& frame) {
    drawBox(frame, kMiddle - 44, kSlotTop, 88, kSlotHeight, kBlack);
    for (int x = kMiddle - 40; x < kMiddle + 40; x += 4) {
        drawBox(frame, x, kSlotTop + 2, 2, 4, kWireOn);  // gold contacts
    }
}

}  // namespace

void Splash::advance() { time_ = std::min(time_ + 1, kEnd); }

void Splash::skip() { time_ = kEnd; }

bool Splash::finished() const { return time_ >= kEnd; }

Frame Splash::draw() const {
    Frame frame;
    drawBox(frame, 0, 0, kFrameWidth, kFrameHeight, kBoard);

    int power = powerDistance(time_);
    for (const Chip& chip : kChips) {
        drawWires(frame, chip, power);
    }
    for (const Chip& chip : kChips) {
        drawChip(frame, chip, power >= wireLength(chip));
    }
    drawSlot(frame);
    drawCartridge(frame, time_);

    if (time_ >= kTitleAppears) {
        drawCentered(frame, kMiddle + 3, 23, "53NNES", kRed, 5);  // a shadow
        drawCentered(frame, kMiddle, 20, "53NNES", kWhite, 5);
        drawCentered(frame, kMiddle, 70, "NES EMULATOR", kWhite);
    }
    return frame;
}
