#include "src/menu/menu.h"

#include <algorithm>
#include <utility>

#include "src/menu/text.h"

namespace {

// Where things are, in pixels
constexpr int kLeft = 16;
constexpr int kTitleTop = 24;
constexpr int kListTop = 48;
constexpr int kListSpacing = 12;
constexpr int kMessageTop = 176;
constexpr int kMessageSpacing = 10;
constexpr int kHelpTop = 216;

constexpr int kGamesShown = 10;
constexpr size_t kLettersPerLine = (kFrameWidth - 2 * kLeft) / kLetterSize;
constexpr size_t kCursorLetters = 2;  // the ">" and a space
constexpr int kMessageLines = 4;

// NES color numbers
constexpr uint8_t kBackground = 0x0F;   // black
constexpr uint8_t kTitleColor = 0x21;   // light blue
constexpr uint8_t kGameColor = 0x10;    // gray
constexpr uint8_t kCursorColor = 0x30;  // white
constexpr uint8_t kErrorColor = 0x26;   // light red
constexpr uint8_t kHelpColor = 0x00;    // dark gray

// Cuts a text into lines, between words where possible.
std::vector<std::string> splitIntoLines(std::string text) {
    std::vector<std::string> lines;
    while (text.size() > kLettersPerLine) {
        size_t end = text.rfind(' ', kLettersPerLine);
        if (end == std::string::npos || end == 0) {
            lines.push_back(text.substr(0, kLettersPerLine));  // one very long word
            text.erase(0, kLettersPerLine);
        } else {
            lines.push_back(text.substr(0, end));
            text.erase(0, end + 1);
        }
    }
    lines.push_back(text);
    return lines;
}

}  // namespace

void Menu::setGames(std::vector<Game> games) {
    std::string path = selected() != nullptr ? selected()->path : "";
    games_ = std::move(games);

    auto same = std::find_if(games_.begin(), games_.end(),
                             [&](const Game& game) { return game.path == path; });
    firstShown_ = 0;
    moveTo(same != games_.end() ? static_cast<int>(same - games_.begin()) : 0);
}

void Menu::moveUp() {
    message_.clear();
    if (!games_.empty()) {
        int count = static_cast<int>(games_.size());
        moveTo((cursor_ + count - 1) % count);
    }
}

void Menu::moveDown() {
    message_.clear();
    if (!games_.empty()) {
        moveTo((cursor_ + 1) % static_cast<int>(games_.size()));
    }
}

void Menu::moveTo(int index) {
    cursor_ = index;
    // Scroll just far enough to see the cursor.
    firstShown_ = std::min(firstShown_, cursor_);
    firstShown_ = std::max(firstShown_, cursor_ - kGamesShown + 1);
}

const Game* Menu::selected() const { return games_.empty() ? nullptr : &games_[cursor_]; }

void Menu::setMessage(const std::string& message) { message_ = message; }

const std::string& Menu::message() const { return message_; }

Frame Menu::draw() const {
    Frame frame;
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            frame.set(x, y, kBackground);
        }
    }

    int count = static_cast<int>(games_.size());
    if (games_.empty()) {
        drawText(frame, kLeft, kTitleTop, "NO GAMES FOUND", kTitleColor);
        drawText(frame, kLeft, kListTop, "PUT .NES FILES IN THE ROMS", kGameColor);
        drawText(frame, kLeft, kListTop + kListSpacing, "FOLDER AND START AGAIN.", kGameColor);
    } else {
        drawText(frame, kLeft, kTitleTop, "CHOOSE A GAME", kTitleColor);
        std::string position = std::to_string(cursor_ + 1) + "/" + std::to_string(count);
        int width = static_cast<int>(position.size()) * kLetterSize;
        drawText(frame, kFrameWidth - kLeft - width, kTitleTop, position, kHelpColor);
    }

    for (int i = firstShown_; i < std::min(count, firstShown_ + kGamesShown); i++) {
        bool atCursor = i == cursor_;
        std::string name = games_[i].name.substr(0, kLettersPerLine - kCursorLetters);
        drawText(frame, kLeft, kListTop + (i - firstShown_) * kListSpacing,
                 (atCursor ? "> " : "  ") + name, atCursor ? kCursorColor : kGameColor);
    }

    if (!message_.empty()) {
        std::vector<std::string> lines = splitIntoLines(message_);
        for (int i = 0; i < std::min(static_cast<int>(lines.size()), kMessageLines); i++) {
            drawText(frame, kLeft, kMessageTop + i * kMessageSpacing, lines[i], kErrorColor);
        }
    }

    drawText(frame, kLeft, kHelpTop, games_.empty() ? "ESC: QUIT" : "B: START  ESC: QUIT",
             kHelpColor);
    return frame;
}
