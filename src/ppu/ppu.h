#pragma once

#include <cstdint>

#include "src/mapper/mapper.h"
#include "src/memory/bus.h"
#include "src/ppu/background.h"
#include "src/ppu/frame.h"
#include "src/ppu/open_bus.h"
#include "src/ppu/ppu_memory.h"
#include "src/ppu/ppu_timing.h"
#include "src/ppu/scroll_registers.h"
#include "src/ppu/sprite_memory.h"
#include "src/ppu/sprites.h"

// The graphics chip (picture processing unit).
//
// The CPU cannot reach the PPU's memory directly. It has to go through these 8
// registers:
//
//   $2000  control   write
//   $2001  mask      write       what to show
//   $2002  status    read        reading also resets the order of $2005/$2006
//   $2003  sprite memory address write
//   $2004  sprite memory data    read and write
//   $2005  scroll    write twice
//   $2006  address   write twice
//   $2007  data      read and write, at the address from $2006
class Ppu : public Bus {
  public:
    // The mapper must outlive the PPU.
    explicit Ppu(Mapper& mapper);

    // Like the reset button: forgets the settings but keeps all memory.
    void reset();

    // Runs for one dot.
    void tick();

    // True while the PPU wants to interrupt the CPU: during vertical blank, if
    // the program asked for it.
    bool nmiRequested() const;

    // The picture. It is complete from line 240 until the next frame starts.
    const Frame& frame() const;

    // How many pictures have been completed.
    uint64_t finishedPictures() const;

    // Expects $2000-$2007. NesBus has already removed the mirroring.
    uint8_t read(uint16_t address) override;
    void write(uint16_t address, uint8_t value) override;

    // For tests and debugging tools. These have no side effects.
    const PpuMemory& memory() const;
    const SpriteMemory& spriteMemory() const;
    const PpuTiming& timing() const;

  private:
    uint8_t readStatus();
    uint8_t readData();
    void moveToNextAddress();

    // While the PPU is not drawing, the cartridge sees the address from $2006.
    void showAddress();

    // Is the background or are the sprites switched on?
    bool isDrawingEnabled() const;

    // Is the PPU busy with a line right now, so that it uses the scroll position?
    bool isDrawing() const;

    void updateBackground();
    void updateSprites();
    SpriteSettings spriteSettings() const;
    void drawPixel();
    uint8_t backgroundPixel(int x) const;
    SpritePixel spritePixel(int x) const;

    // Decides which of the two is in front. The result is 0-15 for a color of the
    // background, or 16-31 for a color of a sprite.
    uint8_t combinePixels(int x);
    uint8_t colorWhileOff() const;

    PpuMemory memory_;
    SpriteMemory spriteMemory_;
    ScrollRegisters scroll_;
    OpenBus openBus_;
    PpuTiming timing_;
    Background background_;
    Sprites sprites_;
    Frame frame_;
    uint64_t finishedPictures_ = 0;

    uint8_t control_ = 0;
    uint8_t mask_ = 0;
    uint8_t readBuffer_ = 0;  // what the next read of $2007 returns

    // The flags in $2002
    bool inVerticalBlank_ = false;
    bool spriteZeroHit_ = false;
    bool spriteOverflow_ = false;
    bool skipVerticalBlank_ = false;  // see readStatus()
};
