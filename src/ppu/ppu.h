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

    // See PpuMemory.
    void useBankTable(const BankTable& table);

    // Like the reset button: forgets the settings but keeps all memory.
    void reset();

    // Runs for one dot.
    void tick();

    // Runs for many dots. The result is the same as calling tick() for each of them,
    // but it is much faster, because it draws 8 pixels at a time and skips the dots
    // where nothing happens. That only works if the CPU leaves the PPU and the
    // cartridge alone in the meantime.
    //
    // It also tells the cartridge how many CPU cycles pass. The first dot must be the
    // first one of a CPU cycle, or the one after the CPU has used the bus.
    void run(int dots);

    // For how many dots can nothing happen that the rest of the console would notice
    // by itself? This may be too low, but never too high.
    int dotsUntilEvent() const;

    // For how many dots does it make no difference whether the PPU runs before or after
    // the CPU reads the status, or writes to sprite memory? Again, this may be too low.
    int dotsUntilStatusChanges() const;
    int dotsUntilSpriteMemoryIsUsed() const;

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

    // Does the work of several dots if it can, but never more than `limit`. Returns
    // how many, or 0 if the next dot needs tick().
    int runBatch(int limit);
    int skipIdleLines(int limit);
    uint32_t fetchTile();
    void drawTile();
    void drawTileWithSprites(int x, uint32_t background, uint8_t* pixels);
    void drawNothing(int count);
    void fetchSprite(int number);

    int dotsUntilLinesCounted(int lines) const;
    int dotsUntilA12Rises() const;

    // For run(): tells the cartridge that time has passed, or that A12 is different from
    // dot number `dot` on, counted from the start of the batch.
    void tellCyclesBefore(int dot);
    void tellA12(int dot, bool high);

    uint16_t backgroundTable() const;

    void updateBackground();
    void updateSprites();
    SpriteSettings spriteSettings() const;
    void drawPixel();
    uint8_t backgroundPixel(int x) const;
    SpritePixel spritePixel(int x) const;

    // Decides which of the two is in front. The result is 0-15 for a color of the
    // background, or 16-31 for a color of a sprite.
    uint8_t combinePixels(int x, uint8_t background, SpritePixel sprite);
    uint8_t colorWhileOff() const;

    Mapper& mapper_;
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

    // Only for run()
    bool cartridgeWatches_;
    int dotsDone_ = 0;    // since the start of run()
    int cyclesTold_ = 0;  // since then, how many the cartridge knows about
};
