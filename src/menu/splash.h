#pragma once

#include "src/ppu/frame.h"

// The short animation when the emulator starts. A cartridge slides into a circuit
// board, power reaches the chips one after another, and the title appears.
class Splash {
  public:
    // Moves on to the next picture.
    void advance();

    // Goes straight to the end.
    void skip();

    bool finished() const;

    Frame draw() const;

  private:
    int time_ = 0;  // in pictures, of which there are about 60 per second
};
