#include "src/ppu/ppu.h"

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

}  // namespace

Ppu::Ppu(Mapper& mapper) : memory_(mapper) {}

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

void Ppu::updateBackground() {
    int dot = timing_.dot();

    // Visible dots do not need the fetches and scroll reloads of blanking.
    if (dot >= 1 && dot <= kFrameWidth) {
        if (dot != 1) background_.shift();
        if (dot & 1) {
            background_.fetch(dot, memory_, scroll_, (control_ & kBackgroundPatterns) ? 0x1000 : 0);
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
    uint16_t patternTable = (control_ & kBackgroundPatterns) != 0 ? 0x1000 : 0x0000;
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
        color = memory_.pixelColor(combinePixels(x));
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

uint8_t Ppu::combinePixels(int x) {
    uint8_t background = backgroundPixel(x);
    SpritePixel sprite = spritePixel(x);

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
