#include "src/ppu/ppu.h"

#include <algorithm>

namespace {

constexpr uint16_t kControl = 0x2000;
constexpr uint16_t kMask = 0x2001;
constexpr uint16_t kStatus = 0x2002;
constexpr uint16_t kSpriteAddress = 0x2003;
constexpr uint16_t kSpriteData = 0x2004;
constexpr uint16_t kScroll = 0x2005;
constexpr uint16_t kAddress = 0x2006;
constexpr uint16_t kData = 0x2007;

constexpr uint16_t kPalettes = 0x3F00;
constexpr uint16_t kA12 = 0x1000;

// Bits of $2000
constexpr uint8_t kMoveDown = 0x04;            // $2007 moves by a row instead of a byte
constexpr uint8_t kSpritePatterns = 0x08;      // the tiles of 8x8 sprites are at $1000
constexpr uint8_t kBackgroundPatterns = 0x10;  // the background's tiles are at $1000
constexpr uint8_t kTallSprites = 0x20;
constexpr uint8_t kNmiEnabled = 0x80;

// Bits of $2001
constexpr uint8_t kGrayscale = 0x01;
constexpr uint8_t kShowBackgroundAtLeft = 0x02;  // also in the first 8 columns
constexpr uint8_t kShowSpritesAtLeft = 0x04;
constexpr uint8_t kShowBackground = 0x08;
constexpr uint8_t kShowSprites = 0x10;

// Bits of $2002
constexpr uint8_t kSpriteOverflow = 0x20;
constexpr uint8_t kSpriteZeroHit = 0x40;
constexpr uint8_t kInVerticalBlank = 0x80;

// Vertical blank starts and ends at dot 1 of these lines.
constexpr int kVerticalBlankStart = 241;
constexpr int kVerticalBlankEnd = 261;

constexpr int kPreparationLine = 261;
constexpr int kDotsPerLine = 341;
constexpr int kLastDot = kDotsPerLine - 1;
constexpr int kFirstSpriteDot = 257;
constexpr int kLastSpriteDot = 320;
constexpr int kLastTileDot = 336;  // of the two tiles for the next line

}  // namespace

Ppu::Ppu(Mapper& mapper)
    : mapper_(mapper), memory_(mapper), cartridgeWatches_(mapper.watchesA12()) {}

void Ppu::useBankTable(const BankTable& table) { memory_.useBankTable(table); }

void Ppu::reset() {
    control_ = 0;
    mask_ = 0;
    readBuffer_ = 0;
    scroll_.resetWriteOrder();
}

void Ppu::tick() {
    timing_.advance(isDrawingEnabled());

    if (isDrawing()) {
        updateBackground();
    }
    if (timing_.isPictureLine() && timing_.dot() >= 1 && timing_.dot() <= kFrameWidth) {
        drawPixel();
        // Sprite fetches and blanking events never happen on a visible pixel.
        return;
    }
    updateSprites();

    if (timing_.isAt(kVerticalBlankStart, 1)) {
        inVerticalBlank_ = !skipVerticalBlank_;
        skipVerticalBlank_ = false;
    } else if (timing_.isAt(kVerticalBlankEnd, 1)) {
        inVerticalBlank_ = false;
        spriteZeroHit_ = false;
        spriteOverflow_ = false;
    } else if (timing_.isAt(0, 0)) {
        openBus_.endFrame();
    } else if (timing_.isAt(kFrameHeight, 0)) {
        finishedPictures_++;
    }
}

void Ppu::run(int dots) {
    dotsDone_ = 0;
    cyclesTold_ = 0;
    while (dotsDone_ < dots) {
        int batch = runBatch(dots - dotsDone_);
        if (batch == 0) {
            tellCyclesBefore(dotsDone_ + 1);
            tick();
            batch = 1;
        }
        dotsDone_ += batch;
    }
    tellCyclesBefore(dots + 1);
}

int Ppu::runBatch(int limit) {
    int dot = timing_.dot();  // The last one that is done. The batch starts after it.
    bool pictureLine = timing_.isPictureLine();
    if (!pictureLine && !timing_.isPreparationLine()) {
        return skipIdleLines(limit);
    }
    if (timing_.isPreparationLine() && dot == 0) {
        return 0;  // The flags of the status are cleared at dot 1.
    }

    if (!isDrawingEnabled()) {
        int count = 0;
        if (dot < kFrameWidth && pictureLine) {
            count = std::min(limit, kFrameWidth - dot);
            drawNothing(count);
        } else if (dot >= kFirstSpriteDot) {
            count = std::min(limit, kLastDot - dot);
        } else if (dot >= 1) {
            count = std::min(limit, kFrameWidth - dot);
        }
        timing_.skip(count);
        return count;
    }

    if (dot % 8 == 0 && limit >= 8) {
        if (dot < kFrameWidth) {
            drawTile();
            return 8;
        } else if (dot < kLastSpriteDot) {
            fetchSprite((dot - kFrameWidth) / 8);
            return 8;
        } else if (dot < kLastTileDot) {
            fetchTile();  // one of the first two of the next line
            return 8;
        }
    }
    if (dot == kLastTileDot + 1 && pictureLine) {
        int count = std::min(limit, kLastDot - dot);
        timing_.skip(count);
        return count;
    }
    return 0;
}

int Ppu::skipIdleLines(int limit) {
    int line = timing_.scanline();
    int dot = timing_.dot();
    int count = 0;
    if (line < kVerticalBlankStart) {
        count = kDotsPerLine - dot;  // up to the start of the next line
    } else if (line > kVerticalBlankStart || dot >= 1) {
        count = (kVerticalBlankEnd - line) * kDotsPerLine - dot;
    }
    count = std::min(count, limit);
    timing_.skip(count);
    return count;
}

// Returns the 8 pixels of the background that the PPU shows during these dots.
uint32_t Ppu::fetchTile() {
    if (cartridgeWatches_) {
        tellA12(1, false);
        tellA12(5, backgroundTable() != 0);
    }
    bool isFirst = timing_.dot() == 0 || timing_.dot() == kLastSpriteDot;
    if (!isFirst) {
        background_.shift();
    }
    uint32_t pixels = background_.fetchWholeTile(memory_, scroll_, backgroundTable());
    scroll_.moveRightOneTile();
    timing_.skip(8);
    return pixels;
}

void Ppu::drawTile() {
    int x = timing_.dot();
    uint32_t background = fetchTile();
    if (x + 8 == kFrameWidth) {
        scroll_.moveDownOnePixel();
    }
    if (!timing_.isPictureLine()) {
        return;
    }

    bool backgroundHidden =
        (mask_ & kShowBackground) == 0 || (x == 0 && (mask_ & kShowBackgroundAtLeft) == 0);
    if (backgroundHidden) {
        background = 0;
    }
    bool spritesHidden =
        (mask_ & kShowSprites) == 0 || (x == 0 && (mask_ & kShowSpritesAtLeft) == 0);

    uint8_t* pixels = frame_.line(timing_.scanline()) + x;
    if (!spritesHidden && sprites_.touches(x)) {
        drawTileWithSprites(x, background, pixels);
        return;
    }
    uint8_t visibleBits = (mask_ & kGrayscale) != 0 ? 0x30 : 0xFF;
    if (background == 0) {
        std::fill_n(pixels, 8, memory_.pixelColor(0) & visibleBits);  // an empty tile
        return;
    }
    for (int i = 0; i < 8; i++) {
        pixels[i] = memory_.pixelColor((background >> (28 - 4 * i)) & 0x0F) & visibleBits;
    }
}

void Ppu::drawTileWithSprites(int x, uint32_t background, uint8_t* pixels) {
    uint8_t visibleBits = (mask_ & kGrayscale) != 0 ? 0x30 : 0xFF;
    for (int i = 0; i < 8; i++) {
        uint8_t color =
            combinePixels(x + i, (background >> (28 - 4 * i)) & 0x0F, sprites_.pixel(x + i));
        pixels[i] = memory_.pixelColor(color) & visibleBits;
    }
}

// The next pixels of the line, while the background and the sprites are both off
void Ppu::drawNothing(int count) {
    uint8_t color = colorWhileOff();
    if ((mask_ & kGrayscale) != 0) {
        color &= 0x30;
    }
    uint8_t* line = frame_.line(timing_.scanline());
    std::fill_n(line + timing_.dot(), count, color);
}

// Does the 8 dots for one of the 8 places for sprites.
void Ppu::fetchSprite(int number) {
    if (cartridgeWatches_) {
        tellA12(1, false);
    }
    timing_.skip(1);
    spriteMemory_.setAddress(0);
    if (number == 0) {
        // Dot 257 also finishes the line of the background and picks the sprites.
        background_.shift();
        background_.fetch(kFirstSpriteDot, memory_, scroll_, backgroundTable());
        scroll_.copyHorizontal();
        sprites_.clear(spriteSettings());
        if (timing_.isPictureLine() &&
            sprites_.prepareLine(timing_.scanline() + 1, spriteMemory_, spriteSettings())) {
            spriteOverflow_ = true;
        }
    }
    if (timing_.isPreparationLine() && number >= 2 && number <= 5) {
        scroll_.copyVertical();  // during dots 280-304
    }
    sprites_.fetchWhole(number, memory_);
    if (cartridgeWatches_) {
        tellA12(5, sprites_.usesSecondTable(number));
    }
    timing_.skip(7);
}

void Ppu::tellCyclesBefore(int dot) {
    if (!cartridgeWatches_) {
        return;
    }
    // A cycle counts from its third dot on.
    int cycles = dot / 3;
    if (cycles > cyclesTold_) {
        mapper_.cpuCyclesPassed(cycles - cyclesTold_);
        cyclesTold_ = cycles;
    }
}

void Ppu::tellA12(int dot, bool high) {
    if (high == memory_.a12()) {
        return;
    }
    tellCyclesBefore(dotsDone_ + dot);
    memory_.setAddress(high ? kA12 : 0);
}

int Ppu::dotsUntilEvent() const {
    // These are where a picture is finished and where vertical blank starts and ends.
    int line = timing_.scanline();
    int dot = timing_.dot();
    int position = line * kDotsPerLine + dot;
    int next = 0;
    for (int event : {kFrameHeight * kDotsPerLine, kVerticalBlankStart * kDotsPerLine + 1,
                      kVerticalBlankEnd * kDotsPerLine + 1}) {
        if (position < event) {
            next = event - position;
            break;
        }
    }
    if (next == 0) {
        // In the next frame. This one may still leave out a dot.
        next = (kPreparationLine + 1) * kDotsPerLine - position - 1;
    }
    int linesUntilIrq = mapper_.linesUntilIrq();
    if (linesUntilIrq > 0) {
        next = std::min(next, dotsUntilLinesCounted(linesUntilIrq));
    }
    return std::max(next, 1);
}

int Ppu::dotsUntilLinesCounted(int lines) const {
    // The cartridge counts once per line, always at the same dot. But with tall sprites
    // it can count several times, although never as often as this.
    bool tallSprites = (control_ & kTallSprites) != 0;
    bool amongSprites = timing_.dot() >= kFirstSpriteDot && timing_.dot() <= kLastSpriteDot;
    int mostPerLine = tallSprites || amongSprites ? 10 : 1;
    int wholeLines = (lines - 1) / mostPerLine;
    int next = dotsUntilA12Rises();
    if (wholeLines == 0) {
        return next;
    }
    // The first line of a frame can count at dot 5 and again at dot 325, which is a bit
    // less than a line. It may also leave out a dot.
    return next + wholeLines * kDotsPerLine - 22;
}

int Ppu::dotsUntilStatusChanges() const {
    int line = timing_.scanline();
    int dot = timing_.dot();
    if (inVerticalBlank_) {
        return 0;  // Reading the status clears this flag.
    }
    if (line == kPreparationLine && dot >= 1) {
        return kDotsPerLine - dot - 1;  // Not past the start of a frame (see OpenBus).
    }
    if (line > kVerticalBlankStart || (line == kVerticalBlankStart && dot >= 1)) {
        return (kVerticalBlankEnd - line) * kDotsPerLine + 1 - dot;
    }

    int dots = (kVerticalBlankStart - line) * kDotsPerLine - dot;
    if (!timing_.isPictureLine() || !isDrawingEnabled()) {
        return dots;
    }
    bool tall = (control_ & kTallSprites) != 0;
    if (!spriteOverflow_) {
        // The PPU picks the sprites for a line at dot 257 of the line before.
        int first = dot < kFirstSpriteDot ? line + 1 : line + 2;
        int crowded = sprites_.nextCrowdedLine(first, spriteMemory_, tall);
        dots = std::min(dots, (crowded - 1 - line) * kDotsPerLine + kFirstSpriteDot - dot);
    }
    if (!spriteZeroHit_) {
        // From dot 257 on, these are the sprites for the next line. They stay, even if the
        // program changes the sprite memory now.
        int left = sprites_.leftOfSpriteZero();  // or -1
        if (left >= 0 && dot >= kFirstSpriteDot) {
            dots = std::min(dots, kDotsPerLine - dot);
        } else if (left >= 0 && dot <= left) {
            dots = std::min(dots, left + 1 - dot);
        } else if (left >= 0 && dot <= left + 8) {
            return 0;
        }
        int top = spriteMemory_.at(0) + 1;
        int nextLine = std::max(top, line + 1);
        if (nextLine < top + (tall ? 16 : 8)) {
            dots = std::min(dots, (nextLine - line) * kDotsPerLine - dot);
        }
    }
    return dots;
}

int Ppu::dotsUntilSpriteMemoryIsUsed() const {
    int line = timing_.scanline();
    int dot = timing_.dot();
    if (line >= kFrameHeight && line < kPreparationLine) {
        return (kPreparationLine - line) * kDotsPerLine - dot;
    }
    return dot < kFirstSpriteDot ? kFirstSpriteDot - dot : 0;
}

// Finds the next dot where A12 can change from 0 to 1 after it was 0 for so long that
// the cartridge counts it.
int Ppu::dotsUntilA12Rises() const {
    int line = timing_.scanline();
    int dot = timing_.dot();
    if (!isDrawingEnabled()) {
        return kPreparationLine * kDotsPerLine;  // It only changes when the CPU wants it.
    }
    if (line >= kFrameHeight && line < kPreparationLine) {
        return (kPreparationLine - line) * kDotsPerLine - dot;
    }

    bool tallSprites = (control_ & kTallSprites) != 0;
    bool backgroundHigh = backgroundTable() != 0;
    bool spritesHigh = tallSprites || (control_ & kSpritePatterns) != 0;
    bool high = memory_.a12();

    // Every tile and every sprite sets the address of its pixels on its fifth dot.
    int nextFifth = dot + 1 + ((4 - dot) & 7);

    // Once A12 is 1, it only drops to 0 for 4 dots between two tiles that use the same
    // table. That is too short to count, so we can go on to the next part of the line.
    if (backgroundHigh && !high && nextFifth < kFirstSpriteDot) {
        return nextFifth - dot;
    }
    if (spritesHigh && dot < kFirstSpriteDot) {
        return kFirstSpriteDot + 4 - dot;
    }
    // The sprites are already picked now, so a new setting does not change them.
    for (; dot >= kFirstSpriteDot && nextFifth <= kLastSpriteDot; nextFifth += 8) {
        if (sprites_.usesSecondTable((nextFifth - kFirstSpriteDot) / 8)) {
            return nextFifth - dot;
        }
    }
    bool amongNextTiles = dot > kLastSpriteDot && high;
    if (backgroundHigh && !amongNextTiles && nextFifth < 337) {
        return std::max(nextFifth, kLastSpriteDot + 5) - dot;
    }
    // Look again at the start of the next line. This one may leave out a dot.
    return std::max(kDotsPerLine - dot - (timing_.isPreparationLine() ? 1 : 0), 1);
}

uint16_t Ppu::backgroundTable() const {
    return (control_ & kBackgroundPatterns) != 0 ? 0x1000 : 0x0000;
}

void Ppu::updateBackground() {
    int dot = timing_.dot();

    // Visible dots do not need the fetches and scroll reloads of blanking.
    if (dot >= 1 && dot <= kFrameWidth) {
        if (dot != 1) background_.shift();
        if (dot & 1) {
            background_.fetch(dot, memory_, scroll_, backgroundTable());
        } else if (dot % 8 == 0) {
            scroll_.moveRightOneTile();
            if (dot == 256) scroll_.moveDownOnePixel();
        }
        return;
    }

    // Dots 321-336 fetch the first two tiles of the next line.
    if (dot == 257 || (dot >= 322 && dot <= 337)) {
        background_.shift();
    }
    uint16_t patternTable = backgroundTable();
    if (dot == 0 && timing_.isPictureLine()) {
        memory_.setAddress(patternTable);  // Nothing is fetched, but mappers see it.
    }
    if (dot == 257 || (dot >= 321 && dot <= 337)) {
        background_.fetch(dot, memory_, scroll_, patternTable);
    }

    if (dot == 328 || dot == 336) {
        scroll_.moveRightOneTile();
    } else if (dot == 257) {
        scroll_.copyHorizontal();  // back to the left edge
    } else if (timing_.isPreparationLine() && dot >= 280 && dot <= 304) {
        scroll_.copyVertical();  // back to the top
    }
}

void Ppu::updateSprites() {
    int dot = timing_.dot();
    if (dot < 257 || dot > 320) {
        return;
    }
    if (dot == 257) {
        sprites_.clear(spriteSettings());
    }
    if (!isDrawing()) {
        return;
    }
    spriteMemory_.setAddress(0);  // The chip leaves it at 0 after using it.

    // The preparation line does not look for sprites, so the first line of the
    // picture never has any.
    if (dot == 257 && timing_.isPictureLine()) {
        int nextLine = timing_.scanline() + 1;
        if (sprites_.prepareLine(nextLine, spriteMemory_, spriteSettings())) {
            spriteOverflow_ = true;
        }
    }
    sprites_.fetch(dot, memory_);
}

SpriteSettings Ppu::spriteSettings() const {
    SpriteSettings settings;
    settings.tall = (control_ & kTallSprites) != 0;
    settings.patternTable = (control_ & kSpritePatterns) != 0 ? 0x1000 : 0x0000;
    return settings;
}

void Ppu::drawPixel() {
    int x = timing_.dot() - 1;
    int y = timing_.scanline();

    uint8_t color = 0;
    if (isDrawingEnabled()) {
        color = memory_.pixelColor(combinePixels(x, backgroundPixel(x), spritePixel(x)));
    } else {
        color = colorWhileOff();
    }
    if ((mask_ & kGrayscale) != 0) {
        color &= 0x30;
    }
    frame_.set(x, y, color);
}

uint8_t Ppu::backgroundPixel(int x) const {
    bool hidden = (mask_ & kShowBackground) == 0 || (x < 8 && (mask_ & kShowBackgroundAtLeft) == 0);
    return hidden ? 0 : background_.pixel(scroll_.fineX());
}

SpritePixel Ppu::spritePixel(int x) const {
    bool hidden = (mask_ & kShowSprites) == 0 || (x < 8 && (mask_ & kShowSpritesAtLeft) == 0);
    return hidden ? SpritePixel{} : sprites_.pixel(x);
}

uint8_t Ppu::combinePixels(int x, uint8_t background, SpritePixel sprite) {
    // Sprite zero hit: a pixel of the first sprite is on top of a pixel of the
    // background. Programs wait for it to know how far the picture has been
    // drawn. It does not matter which of the two is in front. The chip has a
    // quirk that makes it miss the last column.
    if (sprite.isSpriteZero && background != 0 && x != kFrameWidth - 1) {
        spriteZeroHit_ = true;
    }

    bool showSprite = sprite.color != 0 && (background == 0 || !sprite.behindBackground);
    return showSprite ? 16 + sprite.color : background;
}

uint8_t Ppu::colorWhileOff() const {
    // Normally this is the backdrop, color 0. But if the program left the address
    // pointing at a palette entry, the chip shows that one.
    uint16_t address = scroll_.address();
    return memory_.read(address >= kPalettes ? address : kPalettes);
}

bool Ppu::nmiRequested() const { return inVerticalBlank_ && (control_ & kNmiEnabled) != 0; }

uint8_t Ppu::read(uint16_t address) {
    switch (address) {
        case kStatus:
            openBus_.drive(readStatus(), 0xE0);  // There are only 3 flags.
            break;
        case kSpriteData:
            openBus_.drive(spriteMemory_.read(), 0xFF);
            break;
        case kData: {
            bool isColor = scroll_.address() >= kPalettes;
            openBus_.drive(readData(), isColor ? 0x3F : 0xFF);
            break;
        }
        default:
            break;  // Write-only: the program gets what is left on the bus.
    }
    return openBus_.value();
}

void Ppu::write(uint16_t address, uint8_t value) {
    openBus_.drive(value, 0xFF);

    switch (address) {
        case kControl:
            control_ = value;
            scroll_.writeControl(value);
            break;
        case kMask:
            mask_ = value;
            break;
        case kSpriteAddress:
            spriteMemory_.setAddress(value);
            break;
        case kSpriteData:
            spriteMemory_.write(value);
            break;
        case kScroll:
            scroll_.writeScroll(value);
            break;
        case kAddress:
            scroll_.writeAddress(value);
            showAddress();
            break;
        case kData:
            memory_.write(scroll_.address(), value);
            moveToNextAddress();
            break;
        default:
            break;
    }
}

uint8_t Ppu::readStatus() {
    uint8_t status = 0;
    if (inVerticalBlank_) {
        status |= kInVerticalBlank;
    }
    if (spriteZeroHit_) {
        status |= kSpriteZeroHit;
    }
    if (spriteOverflow_) {
        status |= kSpriteOverflow;
    }

    // Reading clears the flag, so a program sees each vertical blank only once.
    inVerticalBlank_ = false;
    // Reading at the very moment before it starts makes the chip miss it.
    if (timing_.isAt(kVerticalBlankStart, 0)) {
        skipVerticalBlank_ = true;
    }

    scroll_.resetWriteOrder();
    return status;
}

uint8_t Ppu::readData() {
    // Memory is too slow to answer in time, so a read returns the byte fetched
    // by the read before it, and fetches a new one for the next.
    uint16_t address = scroll_.address();
    uint8_t result = readBuffer_;
    readBuffer_ = memory_.read(address);

    if (address >= kPalettes) {
        // Palettes are inside the PPU and answer right away. The buffer still
        // gets a byte from outside: the nametable "underneath" the palettes.
        result = memory_.read(address);
        if ((mask_ & kGrayscale) != 0) {
            result &= 0x30;
        }
        readBuffer_ = memory_.read(address - 0x1000);
    }

    moveToNextAddress();
    return result;
}

void Ppu::moveToNextAddress() {
    if (isDrawing()) {
        // The address is also the scroll position, which is in use right now. The
        // chip gets confused and moves it in both directions.
        scroll_.moveRightOneTile();
        scroll_.moveDownOnePixel();
    } else {
        scroll_.addToAddress((control_ & kMoveDown) != 0 ? 32 : 1);
    }
    showAddress();
}

void Ppu::showAddress() {
    if (!isDrawing()) {
        memory_.setAddress(scroll_.address());
    }
}

bool Ppu::isDrawingEnabled() const { return (mask_ & (kShowBackground | kShowSprites)) != 0; }

bool Ppu::isDrawing() const {
    return isDrawingEnabled() && (timing_.isPictureLine() || timing_.isPreparationLine());
}

const Frame& Ppu::frame() const { return frame_; }

uint64_t Ppu::finishedPictures() const { return finishedPictures_; }

const PpuMemory& Ppu::memory() const { return memory_; }

const SpriteMemory& Ppu::spriteMemory() const { return spriteMemory_; }

const PpuTiming& Ppu::timing() const { return timing_; }
